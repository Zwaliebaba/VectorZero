#include "pch.h"

#include "BaseArt.h"
#include "BaseModel.h"
#include "BaseStation.h"
#include "DrawList.h"
#include "Geometry.h"
#include "ModelTable.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StationParts.h"
#include "StationTable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <span>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::BaseSnapshot;
using GameApp::ModuleKind;
using GameApp::StationPlan;
using GameApp::StationSectionKind;
using NeuronClient::StationPart;

namespace GameAppTests
{

namespace
{

/// A base of _sites, each a module of its kind and level or free.
[[nodiscard]] BaseSnapshot BaseOf(std::vector<GameApp::BaseSite> _sites)
{
  BaseSnapshot base;
  base.sites = std::move(_sites);
  return base;
}

[[nodiscard]] std::size_t CountOf(const std::vector<NeuronClient::MeshInstance>& _station, StationPart _part)
{
  const NeuronClient::ModelTable& table = StationTable();
  return static_cast<std::size_t>(
    std::ranges::count_if(_station, [&](const NeuronClient::MeshInstance& _instance)
                          { return table.parts[_instance.part].partId == static_cast<std::uint32_t>(_part); }));
}

} // namespace

// The base drawn as its station (D296, D303, Design/Game/Station.md section 3), from the README's table of parts.
TEST_CLASS(BaseStationTests)
{
public:
  TEST_METHOD(AModuleTakesItsFamilysPlaceWhicheverSiteItStandsOn)
  {
    // D303: the Lab on site 2 stands above Command on site 0, and the Depot on site 3 below it, by family; the free
    // sites are collars together above the keel; the Mine is on the surface.
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1},
                                                          {ModuleKind::Mine, 1},
                                                          {ModuleKind::Lab, 1},
                                                          {ModuleKind::Depot, 2},
                                                          {std::nullopt, 0},
                                                          {std::nullopt, 0}}),
                                                  GameApp::StationGeometryOf(&StationTable()));
    Assert::AreEqual(std::size_t{6}, plan.sections.size());
    Assert::IsTrue(plan.sections[0].kind == StationSectionKind::Keel && !plan.sections[0].site.has_value());
    Assert::IsTrue(plan.sections[1].kind == StationSectionKind::Collar && plan.sections[1].site == 4u);
    Assert::IsTrue(plan.sections[2].kind == StationSectionKind::Collar && plan.sections[2].site == 5u);
    Assert::IsTrue(plan.sections[3].module == ModuleKind::Depot && plan.sections[3].site == 3u);
    Assert::IsTrue(plan.sections[4].module == ModuleKind::Command && plan.sections[4].site == 0u);
    Assert::IsTrue(plan.sections[5].module == ModuleKind::Lab && plan.sections[5].site == 2u);
    // Each stands on the one below: the keel 44 m, a collar 14, Depot 2 20 and Command 1 44 (README section 4).
    Assert::AreEqual(44.0f, plan.sections[1].footMeters);
    Assert::AreEqual(72.0f, plan.sections[3].footMeters);
    Assert::AreEqual(92.0f, plan.sections[4].footMeters);
    Assert::AreEqual(136.0f, plan.sections[5].footMeters);
    Assert::AreEqual(160.0f, plan.heightMeters);
    Assert::AreEqual(std::size_t{1}, plan.works.size());
    Assert::IsTrue(plan.works[0].module == ModuleKind::Mine && plan.works[0].site == 1u);
  }

  TEST_METHOD(TheHomeStationAtTheStartIsTheReadmes)
  {
    // README section 4: the home station with Command 1 and three free sites is 130 m tall.
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1},
                                                          {ModuleKind::Mine, 1},
                                                          {ModuleKind::IceWorks, 1},
                                                          {std::nullopt, 0},
                                                          {std::nullopt, 0},
                                                          {std::nullopt, 0}}),
                                                  GameApp::StationGeometryOf(&StationTable()));
    Assert::AreEqual(130.0f, plan.heightMeters);
    Assert::AreEqual(std::size_t{2}, plan.works.size());
  }

  TEST_METHOD(AnOutpostsCommandStopsAtFourSoItHasFewerCollars)
  {
    // D296: an outpost uses the same parts, shorter. Its Command stops at 4, which opens fewer sites,
    // and every site the snapshot holds is drawn, so the spire has fewer collars.
    std::vector<GameApp::BaseSite> sites = {{ModuleKind::Command, 4}, {ModuleKind::Mine, 1}};
    sites.resize(5);
    const StationPlan small = GameApp::PlanStation(BaseOf(sites), GameApp::StationGeometryOf(&StationTable()));
    sites.resize(10);
    const StationPlan large = GameApp::PlanStation(BaseOf(sites), GameApp::StationGeometryOf(&StationTable()));
    const auto collars = [](const StationPlan& _plan)
    {
      return static_cast<std::size_t>(std::ranges::count_if(_plan.sections, [](const GameApp::StationSection& _section)
                                                            { return _section.kind == StationSectionKind::Collar; }));
    };
    Assert::AreEqual(std::size_t{3}, collars(small));
    Assert::AreEqual(std::size_t{8}, collars(large));
    Assert::IsTrue(small.heightMeters < large.heightMeters);
  }

  TEST_METHOD(EachBaseStandsOverItsOwnBodyAndKeepsTheStartsStripOfItsLimb)
  {
    // C-20: every station is drawn 200 km above its own body, so its horizon lies as deep below the level as that body
    // puts it; and the camera looks down by what keeps the horizon on the line Cradle's station at the start draws it
    // on in the same box, so a shorter or taller spire over any body has the same strip of limb under it.
    struct Body
    {
      double radiusKilometers;
      double depressionDegrees;
    };
    for (const Body body : {Body{1'700.0, 26.5}, Body{2'500.0, 22.2}, Body{1'200.0, 31.0}})
    {
      BaseSnapshot base = BaseOf({{ModuleKind::Command, 1}, {std::nullopt, 0}});
      base.bodyRadiusMeters = body.radiusKilometers * 1'000.0;
      const StationPlan plan = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
      Assert::AreEqual(body.radiusKilometers * 1'000.0, plan.bodyRadiusMeters);
      Assert::AreEqual(body.depressionDegrees, GameApp::HorizonDepressionRadians(plan) * 180.0 / std::numbers::pi, 0.05);
    }

    const NeuronClient::Rect box = {700.0f, 200.0f, 1700.0f, 1450.0f};
    const NeuronClient::Rect frame = {0.0f, 0.0f, 2560.0f, 1706.0f};
    const float axis = (box.left + box.right) * 0.5f;
    const StationPlan start = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1},
                                                           {ModuleKind::Mine, 1},
                                                           {ModuleKind::IceWorks, 1},
                                                           {std::nullopt, 0},
                                                           {std::nullopt, 0},
                                                           {std::nullopt, 0}}),
                                                   GameApp::StationGeometryOf(&StationTable()));
    const float line = GameApp::StationCamera(start, box, frame).HorizonAt(axis);
    Assert::AreEqual(GameApp::StationPitchRadians(), GameApp::StationPitchOnLine(start, box, frame), L"Cradle's start is as it was");

    std::vector<GameApp::BaseSite> grown = {{ModuleKind::Command, 4}, {ModuleKind::Mine, 1}, {ModuleKind::IceWorks, 1}};
    grown.resize(9);
    const std::vector<GameApp::BaseSite> outpost = {
      {ModuleKind::Command, 1}, {ModuleKind::Mine, 1}, {ModuleKind::IceWorks, 1}, {std::nullopt, 0}};
    struct Case
    {
      std::vector<GameApp::BaseSite> sites;
      double radiusKilometers;
    };
    for (const Case& example : {Case{grown, 1'700.0}, Case{outpost, 2'500.0}, Case{outpost, 1'200.0}})
    {
      BaseSnapshot base = BaseOf(example.sites);
      base.bodyRadiusMeters = example.radiusKilometers * 1'000.0;
      StationPlan plan = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
      Assert::IsTrue(std::abs(GameApp::StationCamera(plan, box, frame).HorizonAt(axis) - line) > 1.0f, L"Off the line at the plain pitch");
      plan.pitchRadians = GameApp::StationPitchOnLine(plan, box, frame);
      Assert::AreEqual(line, GameApp::StationCamera(plan, box, frame).HorizonAt(axis), 0.5f, L"On the line at its own pitch");
    }

    // D324: a box that binds the station by its width puts Cradle's own line below the screen; a lowest line holds it.
    const NeuronClient::Rect narrow = {1'148.0f, 189.0f, 1'583.0f, 1'531.0f};
    const NeuronClient::Rect surface = {0.0f, 0.0f, 2'880.0f, 1'920.0f};
    const float narrowAxis = (narrow.left + narrow.right) * 0.5f;
    constexpr float LOWEST = 1'800.0f;
    Assert::IsTrue(GameApp::StationCamera(start, narrow, surface).HorizonAt(narrowAxis) > surface.bottom,
                   L"Off the screen at the plain pitch");
    StationPlan held = start;
    held.pitchRadians = GameApp::StationPitchOnLine(start, narrow, surface, std::nullopt, LOWEST);
    Assert::AreEqual(LOWEST, GameApp::StationCamera(held, narrow, surface).HorizonAt(narrowAxis), 0.5f, L"On the lowest line");
    Assert::AreEqual(GameApp::StationPitchRadians(), GameApp::StationPitchOnLine(start, box, frame, std::nullopt, LOWEST),
                     L"A line above the lowest is kept");
  }

  TEST_METHOD(AModuleNotBuiltOrOnlyQueuedIsACollar)
  {
    BaseSnapshot base = BaseOf({{ModuleKind::Command, 1}, {ModuleKind::Habitat, 0}, {std::nullopt, 0}});
    base.queue.push_back({2, ModuleKind::Shipyard, 1});
    const StationPlan plan = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
    Assert::AreEqual(std::size_t{4}, plan.sections.size());
    Assert::IsTrue(plan.sections[1].kind == StationSectionKind::Collar && plan.sections[1].site == 1u);
    Assert::IsTrue(plan.sections[2].kind == StationSectionKind::Collar && plan.sections[2].site == 2u);
  }

  TEST_METHOD(EachModuleIsItsLevelsPartsAndLit)
  {
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 3},
                                                          {ModuleKind::Habitat, 2},
                                                          {ModuleKind::Dock, 2},
                                                          {ModuleKind::Depot, 3},
                                                          {ModuleKind::Array, 7},
                                                          {std::nullopt, 0}}),
                                                  GameApp::StationGeometryOf(&StationTable()));
    const std::vector<NeuronClient::MeshInstance> station = GameApp::StationInstances(StationTable(), plan, 0.0);
    for (const NeuronClient::MeshInstance& instance : station)
    {
      Assert::IsTrue((instance.flags & NeuronClient::MESH_INSTANCE_HIGHLIGHTS) != 0);
    }
    // README section 4: Command 3 is a core, two decks and a roof; Habitat 2 two rings; Dock 2 two hubs and two arms;
    // Depot 3 two tiers and three tanks; and the Array, past the four its parts show, four masts and a head.
    Assert::AreEqual(std::size_t{1}, CountOf(station, StationPart::CommandCore));
    Assert::AreEqual(std::size_t{2}, CountOf(station, StationPart::CommandDeck));
    Assert::AreEqual(std::size_t{1}, CountOf(station, StationPart::CommandCap));
    Assert::AreEqual(std::size_t{2}, CountOf(station, StationPart::HabitatRing));
    Assert::AreEqual(std::size_t{2}, CountOf(station, StationPart::DockArm));
    Assert::AreEqual(std::size_t{2}, CountOf(station, StationPart::DepotTier));
    Assert::AreEqual(std::size_t{3}, CountOf(station, StationPart::DepotTank));
    Assert::AreEqual(std::size_t{4}, CountOf(station, StationPart::ArrayMast));
    Assert::AreEqual(std::size_t{1}, CountOf(station, StationPart::Keel));
    Assert::AreEqual(std::size_t{1}, CountOf(station, StationPart::Collar));
    // Every built module and the keel are lit; a collar has no lamp (C-16: nothing is dark yet).
    for (const NeuronClient::MeshInstance& instance : station)
    {
      const bool collar = StationTable().parts[instance.part].partId == static_cast<std::uint32_t>(StationPart::Collar);
      Assert::AreEqual(collar ? 0.0f : 1.0f, instance.lamp);
    }
  }

  TEST_METHOD(TheCameraStandsTheStationInItsBoxWhicheverWayItTurns)
  {
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Habitat, 3}, {std::nullopt, 0}}),
                                                  GameApp::StationGeometryOf(&StationTable()));
    const NeuronClient::Rect frame = {0.0f, 0.0f, 1'000.0f, 2'000.0f};
    const NeuronClient::Rect box = {200.0f, 300.0f, 800.0f, 1'500.0f};
    const GameApp::StationCamera camera(plan, box, frame);
    const NeuronClient::Rect& bounds = camera.Bounds();
    Assert::IsTrue(bounds.left >= box.left - 0.5f && bounds.right <= box.right + 0.5f && bounds.top >= box.top - 0.5f);
    Assert::AreEqual(box.bottom, bounds.bottom, 0.5f);
    Assert::IsTrue(std::abs(bounds.Width() - box.Width()) < 0.5f || std::abs(bounds.Height() - box.Height()) < 0.5f,
                   L"It fills the box one way or the other");
    // The axis is the box's middle, and a point turned about it stays on its side of the axis at the same height.
    const NeuronClient::Point foot = camera.ScreenAt({0.0f, 0.0f, 0.0f});
    const NeuronClient::Point head = camera.ScreenAt({0.0f, plan.heightMeters, 0.0f});
    Assert::AreEqual(box.Center().x, foot.x, 0.5f);
    Assert::AreEqual(box.Center().x, head.x, 0.5f);
    // The frame's clip puts a point where ScreenAt says, in the frame's pixels.
    const std::array<float, 4> seen = NeuronClient::MeshClipAt(camera.Clip(), {10.0f, 50.0f, 5.0f});
    const NeuronClient::Point at = camera.ScreenAt({10.0f, 50.0f, 5.0f});
    Assert::AreEqual(at.x, (seen[0] + 1.0f) * 0.5f * frame.Width(), 0.5f);
    Assert::AreEqual(at.y, (1.0f - seen[1]) * 0.5f * frame.Height(), 0.5f);
  }

  TEST_METHOD(TheLeaningCameraLaysTheStationAcrossItsBoxOverTheLimb)
  {
    // D455: the camera is rolled, and the station still stands upright on Cradle: its foot is at the lower left and its
    // head at the upper right, its outline in the box, and the limb runs down to the right where the rays that touch
    // Cradle go.
    StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Habitat, 3}, {std::nullopt, 0}}),
                                            GameApp::StationGeometryOf(&StationTable()));
    plan.lean = GameApp::STATION_LEAN;
    const NeuronClient::Rect frame = {0.0f, 0.0f, 2'000.0f, 1'400.0f};
    const NeuronClient::Rect box = {500.0f, 150.0f, 1'500.0f, 1'250.0f};
    const GameApp::StationCamera camera(plan, box, frame);
    const NeuronClient::Point foot = camera.ScreenAt({0.0f, 0.0f, 0.0f});
    const NeuronClient::Point head = camera.ScreenAt({0.0f, plan.heightMeters, 0.0f});
    Assert::IsTrue(foot.x < head.x && foot.y > head.y, L"From the lower left to the upper right");
    for (const NeuronClient::Point end : {foot, head})
    {
      Assert::IsTrue(end.x > box.left && end.x < box.right && end.y > box.top && end.y < box.bottom, L"In its box");
    }
    const NeuronClient::Rect& bounds = camera.Bounds();
    Assert::IsTrue(bounds.left >= box.left - 0.5f && bounds.right <= box.right + 0.5f && bounds.top >= box.top - 0.5f &&
                   bounds.bottom <= box.bottom + 0.5f);
    Assert::IsTrue(std::abs(bounds.Width() - box.Width()) < 1.0f || std::abs(bounds.Height() - box.Height()) < 1.0f,
                   L"It fills the box one way or the other");
    Assert::AreEqual(box.Center().x, bounds.Center().x, 0.5f);
    Assert::AreEqual(box.Center().y, bounds.Center().y, 0.5f);

    float last = 0.0f;
    for (const float x : {200.0f, 600.0f, 1'000.0f, 1'400.0f, 1'800.0f})
    {
      const float y = camera.HorizonAt(x);
      const std::array<float, 3> ray = camera.RayAt({x, y});
      Assert::AreEqual(-std::sin(GameApp::HorizonDepressionRadians(plan)), static_cast<double>(ray[1]), 1e-4, L"On the horizon");
      Assert::IsTrue(y > last, L"It runs down to the right");
      Assert::IsTrue(camera.RayAt({x, y + 40.0f})[1] < ray[1], L"The ground is below it");
      last = y;
    }
  }

  TEST_METHOD(TheLeaningGlideToTheDockKeepsItsRollAndItsLimb)
  {
    // D455: the glide to the Dock goes in and round the spire from the leaning view as from the upright one: the same
    // roll and focal length, so the same limb, and the ships drawn larger.
    StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 3}, {ModuleKind::Dock, 2}, {ModuleKind::Shipyard, 2}}),
                                            GameApp::StationGeometryOf(&StationTable()));
    plan.lean = GameApp::STATION_LEAN;
    const std::array<GameApp::StationShip, 2> ships = {{{7, CommonLogic::ShipKind::Survey, 0}, {8, CommonLogic::ShipKind::Settler, 1}}};
    const std::vector<GameApp::ShipBerth> berths = GameApp::PlaceShips(plan, ships);
    const NeuronClient::Rect box = {700.0f, 150.0f, 1300.0f, 1200.0f};
    const NeuronClient::Rect frame = {0.0f, 0.0f, 2000.0f, 1300.0f};
    const NeuronClient::Rect room = {500.0f, 100.0f, 1500.0f, 1250.0f};
    const GameApp::StationShot shot = GameApp::DockShot(plan, berths, GameApp::STATION_LEAN_REST_RADIANS);
    const std::optional<GameApp::StationReach> waiting = GameApp::ShipsReach(berths);
    const GameApp::StationCamera rest(plan, box, frame, waiting);
    const GameApp::StationCamera none(plan, box, frame, waiting, {shot, 0.0f, room});
    const GameApp::StationCamera dock(plan, box, frame, waiting, {shot, 1.0f, room});
    Assert::IsTrue(none.Clip() == rest.Clip() && none.Eye() == rest.Eye(), L"At its start it is the rest camera");
    Assert::AreEqual(rest.FocalPixels(), dock.FocalPixels(), 1e-2f);
    Assert::IsTrue(dock.Distance() < rest.Distance(), L"The camera goes in");
    for (const float x : {600.0f, 1'000.0f, 1'400.0f})
    {
      Assert::AreEqual(rest.HorizonAt(x), dock.HorizonAt(x), 0.05f, L"The limb stays");
    }
  }

  TEST_METHOD(LetGoTheStationHoldsThenEasesBackAndRests)
  {
    GameApp::StationTurn turn;
    turn.Drag(0.8);
    Assert::IsTrue(turn.Dragging());
    turn.Release(1'000);
    Assert::AreEqual(0.8, turn.Radians(), 1e-9);
    // It holds, and asks for a frame only when the hold ends.
    turn.Advance(2'000);
    Assert::AreEqual(0.8, turn.Radians(), 1e-9);
    Assert::IsTrue(turn.NextFrameMilliseconds(2'000) == GameApp::STATION_HOLD_MILLISECONDS - 1'000);
    // Then it eases, a frame at the display's pace.
    const std::int64_t easing = 1'000 + GameApp::STATION_HOLD_MILLISECONDS + GameApp::STATION_EASE_MILLISECONDS / 2;
    turn.Advance(easing);
    Assert::IsTrue(turn.Radians() > 0.0 && turn.Radians() < 0.8);
    Assert::IsTrue(turn.NextFrameMilliseconds(easing) == GameApp::STATION_FRAME_MILLISECONDS);
    // At rest, a few frames to settle, then none.
    const std::int64_t done = 1'000 + GameApp::STATION_HOLD_MILLISECONDS + GameApp::STATION_EASE_MILLISECONDS;
    turn.Advance(done);
    Assert::AreEqual(0.0, turn.Radians());
    for (std::uint32_t frame = 0; frame < GameApp::STATION_SETTLE_FRAMES; ++frame)
    {
      Assert::IsTrue(turn.NextFrameMilliseconds(done).has_value());
    }
    Assert::IsFalse(turn.NextFrameMilliseconds(done).has_value());
  }

  TEST_METHOD(TheSkyOfACameraGoneRoundTheSpireIsWhereAFarPointOfTheWorldIs)
  {
    // D307: as the camera goes round the spire, for the glide to the Dock (C-18) or the arrival's free look (C-19), a star
    // stands where a point of the world very far along its direction is drawn from there, and it moves across the screen.
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Habitat, 3}, {std::nullopt, 0}}),
                                                  GameApp::StationGeometryOf(&StationTable()));
    const NeuronClient::Rect frame = {0.0f, 0.0f, 1'000.0f, 2'000.0f};
    const GameApp::StationCamera camera(plan, {200.0f, 300.0f, 800.0f, 1'500.0f}, frame);
    const NeuronClient::Size viewport = {frame.Width(), frame.Height()};
    const std::array<float, 3> star = {0.30f, 0.45f, -0.84f}; // behind the station and above it, in the world's frame
    const NeuronClient::Point rested = GameApp::SkyPixel(camera.Sky(0.0), viewport, star).value_or(NeuronClient::Point{});
    for (const double orbit : {0.0, 0.25, -0.6})
    {
      const std::optional<NeuronClient::Point> drawn = GameApp::SkyPixel(camera.Sky(orbit), viewport, star);
      Assert::IsTrue(drawn.has_value(), L"The star is in front of the camera");
      const NeuronClient::Point seen = drawn.value_or(NeuronClient::Point{});
      // The camera gone round by orbit sees the world as the resting camera sees it turned back by orbit; 10^8 m out, the
      // camera's place round the station is lost in the distance.
      const float cosine = static_cast<float>(std::cos(orbit));
      const float sine = static_cast<float>(std::sin(orbit));
      constexpr float FAR_METERS = 1.0e8f;
      const NeuronClient::Point distant = camera.ScreenAt(
        {(cosine * star[0] - sine * star[2]) * FAR_METERS, star[1] * FAR_METERS, (cosine * star[2] + sine * star[0]) * FAR_METERS});
      Assert::AreEqual(distant.x, seen.x, 0.5f);
      Assert::AreEqual(distant.y, seen.y, 0.5f);
      if (orbit != 0.0)
      {
        Assert::IsTrue(std::abs(seen.x - rested.x) > 50.0f, L"Moving the camera moves the star across the screen");
      }
    }
  }

  TEST_METHOD(MovingOrResizingTheStationsBoxKeepsItsSky)
  {
    // D307: the stars are the camera's sky, not the screen's. A box moved by a scroll or a panel takes the station and its
    // sky with it, together; a box twice as large draws both twice as large about the station's foot.
    const StationPlan plan =
      GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1}, {std::nullopt, 0}}), GameApp::StationGeometryOf(&StationTable()));
    const NeuronClient::Rect frame = {0.0f, 0.0f, 2'000.0f, 1'400.0f};
    const NeuronClient::Size viewport = {frame.Width(), frame.Height()};
    const std::array<float, 3> star = {-0.20f, 0.50f, -0.84f};
    const auto offset = [&](const NeuronClient::Rect& _box)
    {
      const GameApp::StationCamera camera(plan, _box, frame);
      const NeuronClient::Point foot = camera.ScreenAt({0.0f, 0.0f, 0.0f});
      const NeuronClient::Point seen = GameApp::SkyPixel(camera.Sky(0.0), viewport, star).value_or(NeuronClient::Point{});
      return NeuronClient::Point{seen.x - foot.x, seen.y - foot.y};
    };
    const NeuronClient::Point rest = offset({300.0f, 200.0f, 900.0f, 1'000.0f});
    const NeuronClient::Point moved = offset({420.0f, 90.0f, 1'020.0f, 890.0f});
    Assert::AreEqual(rest.x, moved.x, 0.05f);
    Assert::AreEqual(rest.y, moved.y, 0.05f);
    const NeuronClient::Point larger = offset({300.0f, 200.0f, 1'500.0f, 1'800.0f});
    Assert::AreEqual(2.0f * rest.x, larger.x, 0.1f);
    Assert::AreEqual(2.0f * rest.y, larger.y, 0.1f);
  }

  TEST_METHOD(TheSkyDimsSmoothlyAsTheViewFillsWithLightAndNeverPassesTheMaps)
  {
    // D193, D307: the system map's brightness with nothing lit, a quarter with the whole view lit, falling all the way and
    // with no step between, and never brighter than the map's whatever share it is handed.
    Assert::AreEqual(1.0f, GameApp::SkyBrightness(0.0f), 1e-6f);
    Assert::AreEqual(0.25f, GameApp::SkyBrightness(1.0f), 1e-6f);
    Assert::AreEqual(1.0f, GameApp::SkyBrightness(-0.5f), 1e-6f);
    Assert::AreEqual(0.25f, GameApp::SkyBrightness(3.0f), 1e-6f);
    float last = GameApp::SkyBrightness(0.0f);
    for (int step = 1; step <= 100; ++step)
    {
      const float now = GameApp::SkyBrightness(static_cast<float>(step) / 100.0f);
      Assert::IsTrue(now < last && last - now < 0.031f, L"It falls, a little at each step");
      last = now;
    }
  }

  TEST_METHOD(TheLitShareIsTheDaySideAndCountsEachPlaceOnce)
  {
    const NeuronClient::Rect view = {0.0f, 0.0f, 400.0f, 300.0f};
    Assert::AreEqual(0.0f, GameApp::LitShare(view, {}, {}), 1e-6f);
    // A disc over the whole view, lit from the viewer, is all day; lit from the right, its right half.
    const GameApp::LitDisc full = {{200.0f, 150.0f}, 10'000.0f, {0.0f, 0.0f, 1.0f}, 1.0f};
    Assert::AreEqual(1.0f, GameApp::LitShare(view, std::array{full}, {}), 1e-3f);
    const GameApp::LitDisc half = {{200.0f, 150.0f}, 10'000.0f, {1.0f, 0.0f, 0.0f}, 1.0f};
    Assert::AreEqual(0.5f, GameApp::LitShare(view, std::array{half}, {}), 0.02f);
    // At its weight; and the station over the lit disc is counted once.
    const GameApp::LitDisc faint = {{200.0f, 150.0f}, 10'000.0f, {0.0f, 0.0f, 1.0f}, 0.55f};
    Assert::AreEqual(0.55f, GameApp::LitShare(view, std::array{faint}, {}), 1e-3f);
    const std::array<NeuronClient::Rect, 1> station = {NeuronClient::Rect{0.0f, 0.0f, 400.0f, 150.0f}};
    Assert::AreEqual(1.0f, GameApp::LitShare(view, std::array{full}, station), 1e-3f);
    Assert::AreEqual(0.5f + 0.5f * 0.55f, GameApp::LitShare(view, std::array{faint}, station), 0.02f);
  }

  TEST_METHOD(WithNoClockItComesBackAtOnce)
  {
    GameApp::StationTurn turn;
    turn.Drag(-0.5);
    turn.Release(std::nullopt);
    Assert::AreEqual(0.0, turn.Radians());
    Assert::IsFalse(turn.Dragging());
  }

  TEST_METHOD(AQueuedModuleOutlinesItsCollarAndOneUnderWayRisesInItsFrame)
  {
    // C-17: a build waiting for a crew leaves its site a collar, outlined by its lamps' spill; one under way stands at its
    // family's place (D303), dark inside a frame of struts.
    BaseSnapshot base = BaseOf({{ModuleKind::Command, 1}, {ModuleKind::Mine, 1}, {std::nullopt, 0}, {std::nullopt, 0}});
    GameApp::BaseQueueEntry habitat{2, ModuleKind::Habitat, 1};
    habitat.done = base.now + CommonLogic::SimDuration::Minutes(10);
    base.queue = {habitat, {3, ModuleKind::Lab, 1}};
    const StationPlan plan = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
    const auto at = [&](std::uint32_t _site)
    { return *std::ranges::find_if(plan.sections, [&](const GameApp::StationSection& _section) { return _section.site == _site; }); };
    Assert::IsTrue(at(3).kind == StationSectionKind::Collar && at(3).state == GameApp::StationState::Planned);
    Assert::IsTrue(at(2).kind == StationSectionKind::Module && at(2).module == ModuleKind::Habitat &&
                   at(2).state == GameApp::StationState::Rising);
    Assert::IsTrue(at(2).footMeters < at(0).footMeters, L"The Habitat rises below Command, at its family's place");
    const std::vector<NeuronClient::MeshInstance> station = GameApp::StationInstances(StationTable(), plan, 0.0);
    Assert::AreEqual(std::size_t{1}, CountOf(station, StationPart::BuildFrame));
    for (const NeuronClient::MeshInstance& instance : station)
    {
      const std::uint32_t part = StationTable().parts[instance.part].partId;
      if (part == static_cast<std::uint32_t>(StationPart::HabitatRing))
      {
        Assert::AreEqual(0.0f, instance.lamp, L"A rising module is dark");
      }
      if (part == static_cast<std::uint32_t>(StationPart::BuildFrame))
      {
        Assert::AreEqual(1.0f, instance.lamp, L"The frame's work lamps burn while the build runs");
      }
      if (part == static_cast<std::uint32_t>(StationPart::Collar))
      {
        Assert::AreEqual(1.0f, instance.lamp, L"A planned collar is outlined by the lamps' spill");
      }
    }
  }

  TEST_METHOD(AnUpgradeUnderWayStaysLitInItsFrame)
  {
    BaseSnapshot base = BaseOf({{ModuleKind::Command, 1}, {std::nullopt, 0}});
    GameApp::BaseQueueEntry command{0, ModuleKind::Command, 2};
    command.done = base.now + CommonLogic::SimDuration::Hours(15);
    base.queue = {command};
    const StationPlan plan = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
    const auto found = std::ranges::find(plan.sections, std::optional<std::uint32_t>{0u}, &GameApp::StationSection::site);
    Assert::IsTrue(found->state == GameApp::StationState::Upgrading && found->level == 1, L"Drawn at the level it stands at");
    const std::vector<NeuronClient::MeshInstance> station = GameApp::StationInstances(StationTable(), plan, 0.0);
    Assert::AreEqual(std::size_t{1}, CountOf(station, StationPart::BuildFrame));
    for (const NeuronClient::MeshInstance& instance : station)
    {
      if (StationTable().parts[instance.part].partId == static_cast<std::uint32_t>(StationPart::CommandCore))
      {
        Assert::AreEqual(1.0f, instance.lamp);
      }
    }
  }

  TEST_METHOD(AWorksLightsGoOutWhileItsOutputIsLost)
  {
    // C-17: a Mine whose store is full loses what it makes, and its lights on the ice go out; the Ice works stays lit.
    BaseSnapshot base = BaseOf({{ModuleKind::Command, 1}, {ModuleKind::Mine, 1}, {ModuleKind::IceWorks, 1}});
    base.pool.materials = {1'500, 1'500, 0, 60};
    base.pool.propellant = {100, 600, 0, 10};
    const StationPlan plan = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
    Assert::AreEqual(std::size_t{2}, plan.works.size());
    Assert::IsFalse(plan.works[0].lit, L"The Mine, its output lost");
    Assert::IsTrue(plan.works[1].lit);
  }

  TEST_METHOD(ARecoveringBaseShowsItsLightsAtAShareUntilOutputReturns)
  {
    // D284: after a sack the lights stand at a share until output returns, and then at full.
    BaseSnapshot base = BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Habitat, 1}});
    base.recoveringUntil = base.now + CommonLogic::SimDuration::Days(2);
    const StationPlan recovering = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
    Assert::AreEqual(GameApp::RECOVERY_LAMP_SHARE, recovering.lampShare);
    for (const NeuronClient::MeshInstance& instance : GameApp::StationInstances(StationTable(), recovering, 0.0))
    {
      Assert::AreEqual(GameApp::RECOVERY_LAMP_SHARE, instance.lamp);
    }
    base.now = *base.recoveringUntil;
    Assert::AreEqual(1.0f, GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable())).lampShare, L"Output has returned");
  }

  TEST_METHOD(EachKindOfShipHasItsOwnHullAtTheTablesSize)
  {
    // C-18, README section 5: a hull for each kind, told apart in silhouette, and its size the baked table's, at true scale.
    const std::array<std::pair<CommonLogic::ShipKind, StationPart>, 5> hulls = {
      {{CommonLogic::ShipKind::Survey, StationPart::SurveyShip},
       {CommonLogic::ShipKind::Settler, StationPart::Settler},
       {CommonLogic::ShipKind::Guard, StationPart::GuardShip},
       {CommonLogic::ShipKind::Trader, StationPart::Trader},
       {CommonLogic::ShipKind::Freighter, StationPart::Freighter}}};
    for (const auto& [kind, hull] : hulls)
    {
      Assert::IsTrue(GameApp::HullOf(kind) == hull);
    }
    for (const StationPart hull : {StationPart::SeatShip, StationPart::SurveyShip, StationPart::GuardShip, StationPart::Freighter,
                                   StationPart::Settler, StationPart::Trader, StationPart::Raider})
    {
      const Box& box = PART_BOXES[static_cast<std::size_t>(hull)];
      const GameApp::HullSize size = GameApp::HullSizeOf(hull);
      Assert::AreEqual(box.high[2] - box.low[2], size.lengthMeters, 0.11f, L"Its length, nose to tail");
      Assert::AreEqual(box.high[0], size.halfWidthMeters, 0.11f);
      Assert::AreEqual(box.high[1], size.halfHeightMeters, 0.11f);
    }
  }

  TEST_METHOD(ShipsWaitAtTheDocksArmsNoseOutAndInLineBeyond)
  {
    // C-18, README section 4: a ship's tail at its arm's berth, 55 m out and 6 m up the arm, its nose out along the arm;
    // the first arm the topmost, and the arms to one side and the other in turn; past the arms Command's two berths, and
    // then in line beyond, by its slot, so that it keeps its place whoever leaves.
    const StationPlan plan =
      GameApp::PlanStation(BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Dock, 2}}), GameApp::StationGeometryOf(&StationTable()));
    const std::array<GameApp::StationShip, 4> ships = {{{7, CommonLogic::ShipKind::Survey, 0},
                                                        {8, CommonLogic::ShipKind::Guard, 1},
                                                        {9, CommonLogic::ShipKind::Settler, 4},
                                                        {10, CommonLogic::ShipKind::Freighter, 2}}};
    const std::vector<GameApp::ShipBerth> berths = GameApp::PlaceShips(plan, ships);
    Assert::AreEqual(std::size_t{4}, berths.size());
    const auto tail = [&](const GameApp::ShipBerth& _berth)
    { return NeuronClient::MeshPointAt(_berth.world, {0.0f, 0.0f, 0.5f * GameApp::HullSizeOf(_berth.hull).lengthMeters}); };
    const auto nose = [&](const GameApp::ShipBerth& _berth)
    { return NeuronClient::MeshPointAt(_berth.world, {0.0f, 0.0f, -0.5f * GameApp::HullSizeOf(_berth.hull).lengthMeters}); };
    // The Dock stands on the keel's 44 m, two arms of 12 m: the first at 56 m, the second at 44.
    Assert::IsTrue(berths[0].ship == 7 && berths[0].hull == StationPart::SurveyShip);
    Assert::AreEqual(55.0f, tail(berths[0])[0], 1e-3f);
    Assert::AreEqual(62.0f, tail(berths[0])[1], 1e-3f);
    Assert::AreEqual(100.0f, nose(berths[0])[0], 1e-3f, L"Nose out: 45 m further along +X");
    Assert::AreEqual(-55.0f, tail(berths[1])[0], 1e-3f, L"The second arm, on the other side");
    Assert::AreEqual(50.0f, tail(berths[1])[1], 1e-3f);
    Assert::AreEqual(-115.0f, nose(berths[1])[0], 1e-3f);
    // Past the arms, Command's two berths (slots 2 and 3), then in line beyond the first arm's ship, a settler's length
    // and a gap out.
    Assert::AreEqual(185.0f, tail(berths[2])[0], 1e-3f);
    Assert::AreEqual(62.0f, tail(berths[2])[1], 1e-3f);
    Assert::IsTrue(berths[3].away == std::array<float, 3>{0.0f, 0.0f, 1.0f} && berths[3].world[11] > 36.0f,
                   L"The freighter at Command's lock");
    for (std::size_t index = 0; index < 3; ++index)
    {
      const GameApp::ShipBerth& berth = berths[index];
      Assert::IsTrue(berth.nose == berth.away, L"It backs off along its nose, out from its arm");
      Assert::AreEqual(1.0f, std::abs(berth.nose[0]), 1e-6f);
    }
  }

  TEST_METHOD(AShipTakesTheFirstBerthNoHullCrosses)
  {
    // B8 of the models' review of 18 December 2026: two arms on one side of the Dock stand two hubs apart, 24 m, and a
    // Settler is 35.4 m across, so beside anything but a Freighter it passed through its neighbour.
    using CommonLogic::ShipKind;
    const StationPlan plan =
      GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1}, {ModuleKind::Dock, 5}}), GameApp::StationGeometryOf(&StationTable()));
    std::vector<GameApp::StationShip> waiting;
    const auto come = [&](ShipKind _kind)
    {
      const std::uint32_t slot = GameApp::BerthSlotFor(plan, waiting, _kind);
      waiting.push_back({static_cast<std::uint32_t>(waiting.size()), _kind, slot});
      return slot;
    };
    // An empty Dock: each takes the first arm free, and a Settler beside a Survey ship's arm takes the next side's.
    Assert::AreEqual(0u, come(ShipKind::Survey));
    Assert::AreEqual(1u, come(ShipKind::Settler));
    Assert::AreEqual(2u, come(ShipKind::Freighter), L"A Freighter clears a Survey ship");
    Assert::AreEqual(4u, come(ShipKind::Guard), L"Not arm 3, beside the Settler: the next arm on the other side");
    Assert::AreEqual(3u, come(ShipKind::Freighter), L"A Freighter is the one hull a Settler clears");
    // The arms are full: Command's two berths take a small hull, and neither a Settler nor the Trader.
    Assert::AreEqual(5u, come(ShipKind::Survey));
    Assert::AreEqual(7u, come(ShipKind::Trader), L"In line beyond the first arm, not at Command's face");
    Assert::AreEqual(8u, come(ShipKind::Settler), L"In line beyond the second arm");
    Assert::AreEqual(11u, come(ShipKind::Settler), L"Not beside the Trader or the Settler: beyond the fifth arm");
    Assert::AreEqual(6u, come(ShipKind::Guard), L"Command's second berth");
    // Whatever the order, no two ships that stand beside each other are taller together than the arms are apart.
    const float apart = 2.0f * plan.geometry.dockHubTop.heightMeters;
    const std::vector<GameApp::ShipBerth> berths = GameApp::PlaceShips(plan, waiting);
    const auto tail = [&](const GameApp::ShipBerth& _berth)
    { return NeuronClient::MeshPointAt(_berth.world, {0.0f, 0.0f, 0.5f * GameApp::HullSizeOf(_berth.hull).lengthMeters}); };
    std::size_t pairs = 0;
    for (const GameApp::ShipBerth& one : berths)
    {
      for (const GameApp::ShipBerth& other : berths)
      {
        // Beside each other: at arms of one side, as far out in line, one arm of that side apart.
        const bool beside = one.ship != other.ship && one.nose == other.nose && one.away == one.nose && other.away == other.nose &&
                            std::abs(tail(one)[0] - tail(other)[0]) < 1.0f && std::abs(tail(one)[1] - tail(other)[1]) < apart + 1.0f;
        pairs += beside ? 1 : 0;
        if (beside)
        {
          Assert::IsTrue(GameApp::HullSizeOf(one.hull).halfHeightMeters + GameApp::HullSizeOf(other.hull).halfHeightMeters < apart,
                         L"Two hulls beside each other clear each other");
        }
      }
    }
    Assert::IsTrue(pairs >= 6, L"The Dock's arms hold ships beside each other");
    // A ship keeps its slot, so one that leaves frees its own: the next Settler takes arm 1 again, not the line.
    std::erase_if(waiting, [](const GameApp::StationShip& _ship) { return _ship.slot == 1; });
    Assert::AreEqual(1u, GameApp::BerthSlotFor(plan, waiting, ShipKind::Settler));
    // Without a Dock Command's face is the only berth, the Trader's too.
    const StationPlan bare =
      GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1}, {std::nullopt, 0}}), GameApp::StationGeometryOf(&StationTable()));
    const std::array<GameApp::StationShip, 1> first = {{{7, ShipKind::Settler, 0}}};
    Assert::AreEqual(1u, GameApp::BerthSlotFor(bare, first, ShipKind::Trader));
    Assert::AreEqual(0u, GameApp::BerthSlotFor(bare, {}, ShipKind::Settler));
  }

  TEST_METHOD(WithoutADockShipsWaitAtCommandBesideTheSeatsShip)
  {
    // C-18: Command's berths (D97), along the lock's face to either side of the seat's ship, nose out to its side, at
    // the lock's height; with neither Command nor a Dock no ship has a berth, and the seat's ship stands nowhere.
    const StationPlan plan =
      GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1}, {std::nullopt, 0}}), GameApp::StationGeometryOf(&StationTable()));
    const std::array<GameApp::StationShip, 2> ships = {{{7, CommonLogic::ShipKind::Survey, 0}, {8, CommonLogic::ShipKind::Settler, 1}}};
    const std::vector<GameApp::ShipBerth> berths = GameApp::PlaceShips(plan, ships);
    Assert::AreEqual(std::size_t{2}, berths.size());
    const std::optional<NeuronClient::MeshTransform> seat = GameApp::SeatShipAt(plan);
    Assert::IsTrue(seat.has_value());
    const NeuronClient::MeshTransform lock = seat.value_or(NeuronClient::MeshTransform{});
    // The lock is 15 m up Command's 36 m core, on its face 36 m toward +Z: Command stands on the keel and one collar.
    const float command = 44.0f + 14.0f;
    Assert::AreEqual(command + 15.0f, lock[7], 1e-3f);
    Assert::IsTrue(lock[11] > 36.0f, L"Out from the lock's face");
    Assert::IsTrue(berths[0].world[3] > 0.0f && berths[1].world[3] < 0.0f, L"One to either side");
    for (const GameApp::ShipBerth& berth : berths)
    {
      const float length = GameApp::HullSizeOf(berth.hull).lengthMeters;
      const std::array<float, 3> nose = NeuronClient::MeshPointAt(berth.world, {0.0f, 0.0f, -0.5f * length});
      const std::array<float, 3> tail = NeuronClient::MeshPointAt(berth.world, {0.0f, 0.0f, 0.5f * length});
      Assert::AreEqual(length, std::abs(nose[0] - tail[0]), 1e-3f, L"Along the face");
      Assert::IsTrue(std::abs(nose[0]) > std::abs(tail[0]), L"Nose out to its side");
      Assert::IsTrue(std::abs(tail[0]) > 5.0f, L"Clear of the seat's ship");
      Assert::AreEqual(command + 15.0f, berth.world[7], 1e-3f, L"At the lock's height");
      Assert::IsTrue(berth.world[11] - GameApp::HullSizeOf(berth.hull).halfWidthMeters > 36.0f, L"Out from the face");
      Assert::IsTrue(berth.away == std::array<float, 3>{0.0f, 0.0f, 1.0f});
    }
    Assert::IsTrue(
      GameApp::PlaceShips(GameApp::PlanStation(BaseOf({{std::nullopt, 0}}), GameApp::StationGeometryOf(&StationTable())), ships).empty());
    Assert::IsFalse(
      GameApp::SeatShipAt(GameApp::PlanStation(BaseOf({{std::nullopt, 0}}), GameApp::StationGeometryOf(&StationTable()))).has_value());
  }

  TEST_METHOD(ShipsStandByThePointsTheTableNames)
  {
    // ADR-077: the berth and the lock are the parts' named points, not the code's. A table that moves them moves the ships.
    NeuronClient::ModelTable moved = StationTable();
    for (NeuronClient::ModelAttach& attach : moved.attaches)
    {
      if (attach.name == NeuronClient::STATION_BERTH_NODE)
      {
        attach.position = {60.0f, 7.0f, 0.0f};
        attach.forward = {0.0f, 0.0f, -1.0f}; // nose along -Z, square to the arm
      }
      if (attach.name == NeuronClient::STATION_LOCK_NODE)
      {
        attach.position = {0.0f, 20.0f, 40.0f};
      }
    }
    const GameApp::StationGeometry geometry = GameApp::StationGeometryOf(&moved);
    Assert::IsTrue(geometry.berth == std::array<float, 3>{60.0f, 7.0f, 0.0f});
    Assert::IsTrue(geometry.lock == std::array<float, 3>{0.0f, 20.0f, 40.0f});
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Dock, 1}}), geometry);
    const std::array<GameApp::StationShip, 1> ships = {{{7, CommonLogic::ShipKind::Settler, 0}}};
    const GameApp::ShipBerth berth = GameApp::PlaceShips(plan, ships).front();
    const float half = 0.5f * GameApp::HullSizeOf(berth.hull).lengthMeters;
    Assert::AreEqual(60.0f, berth.world[3], 1e-3f);
    Assert::AreEqual(-half, berth.world[11], 1e-3f, L"Out along the berth's nose");
    Assert::AreEqual(-1.0f, berth.nose[2], 1e-6f);
    const NeuronClient::MeshTransform seat = GameApp::SeatShipAt(plan).value_or(NeuronClient::MeshTransform{});
    Assert::AreEqual(40.0f + GameApp::SEAT_SHIP_OUT_METERS, seat[11], 1e-3f);
    // Without a table the seed's points stand.
    Assert::IsTrue(GameApp::StationGeometryOf(nullptr).berth == GameApp::StationGeometry{}.berth);
  }

  TEST_METHOD(ALampsLightIsMeasuredAgainstTheStarInLux)
  {
    // ADR-078: the star at the station is the Sun's 128,000 lux at 1 AU over Hollin's 8.6 AU squared, 1.35 per cent of it
    // (D193's 1.3 per cent); its light in the scene is the star's colour decoded, whose luminance those lux are.
    Assert::AreEqual(128'000.0 / (8.6 * 8.6), GameApp::StationStarLux(), 1e-9);
    Assert::AreEqual(1'730.66, GameApp::StationStarLux(), 0.01);
    const std::array<float, 4> star = GameApp::LinearFromDisplay(GameApp::STATION_STAR_COLOR);
    const double luminance = 0.2126 * star[0] + 0.7152 * star[1] + 0.0722 * star[2];
    const NeuronClient::MeshLightScale scale = GameApp::StationLightScale();
    Assert::AreEqual(luminance, scale.scenePerLux * GameApp::StationStarLux(), 1e-9, L"the star's lux are its luminance");
    Assert::AreEqual(1.73066, scale.reachLux, 1e-4, L"a light reaches to a thousandth of the star");

    // A white lamp of 1,000 cd on a part lights a face 2 m off with 250 lux, a 6.9th of the star's luminance there...
    NeuronClient::ModelTable table = StationTable();
    NeuronClient::ModelLight lamp;
    lamp.partId = table.parts[0].partId;
    lamp.intensityCandela = 1'000.0f;
    table.parts[0].firstLight = static_cast<std::uint32_t>(table.lights.size());
    table.parts[0].lightCount = 1;
    table.lights.push_back(lamp);
    NeuronClient::MeshInstance instance;
    instance.part = 0;
    instance.lamp = 1.0f;
    const GameApp::StationLights lit = GameApp::LightStation(table, std::span(&instance, 1));
    Assert::AreEqual(std::size_t{1}, lit.lights.size());
    const double atTwoMeters = static_cast<double>(lit.lights[0].color[1]) / 4.0;
    Assert::AreEqual(250.0 * scale.scenePerLux, atTwoMeters, 1e-6);
    Assert::AreEqual(250.0 / GameApp::StationStarLux(), atTwoMeters / luminance, 1e-6);
    // ...and reaches sqrt(1,000 / 1.73) m, about 24 m; the part it stands on is lit by it.
    Assert::AreEqual(std::sqrt(1'000.0 / scale.reachLux), static_cast<double>(lit.lights[0].reachMeters), 1e-3);
    Assert::AreEqual(std::uint16_t{1}, instance.lightCount);
    // At the recovery's share (D284) it gives a quarter, and reaches as far: its map is the same.
    instance.lamp = GameApp::RECOVERY_LAMP_SHARE;
    const GameApp::StationLights dim = GameApp::LightStation(table, std::span(&instance, 1));
    Assert::AreEqual(lit.lights[0].color[1] * GameApp::RECOVERY_LAMP_SHARE, dim.lights[0].color[1], 1e-6f);
    Assert::AreEqual(lit.lights[0].reachMeters, dim.lights[0].reachMeters);
    // A light that is no part's lamp (C-46: the core's face) is given with the instances: it follows the lamps' lights
    // and is assigned as they are, to the parts its reach meets.
    NeuronClient::MeshLight more;
    more.position = {0.0f, 10.0f, 0.0f};
    more.reachMeters = 5.0f;
    more.color = {4.0f, 2.0f, 1.0f};
    instance.lamp = 1.0f;
    const GameApp::StationLights both = GameApp::LightStation(table, std::span(&instance, 1), std::span(&more, 1));
    Assert::AreEqual(std::size_t{2}, both.lights.size());
    Assert::IsTrue(both.lights[1].position == more.position && both.lights[1].color == more.color);
    Assert::AreEqual(std::uint16_t{2}, instance.lightCount);
    more.position = {0.0f, 500.0f, 0.0f};
    static_cast<void>(GameApp::LightStation(table, std::span(&instance, 1), std::span(&more, 1)));
    Assert::AreEqual(std::uint16_t{1}, instance.lightCount, L"Out of its reach, it lights nothing");
  }

  TEST_METHOD(TheStackIsTheTopsTheTableNames)
  {
    // D318: a module's height and where each part stands come from the parts' Tops and sockets. Taller Command decks
    // make Command taller, lift its cap and everything above it; a boom's socket moves its boom.
    NeuronClient::ModelTable taller = StationTable();
    for (NeuronClient::ModelAttach& attach : taller.attaches)
    {
      if (attach.partId == static_cast<std::uint32_t>(StationPart::CommandDeck) && attach.name == NeuronClient::STATION_TOP_NODE)
      {
        attach.position[1] = 15.0f;
      }
      if (attach.partId == static_cast<std::uint32_t>(StationPart::LabCore) && attach.name == NeuronClient::STATION_BOOM1_NODE)
      {
        attach.position[1] = 8.0f;
        attach.forward = {0.0f, 0.0f, 1.0f}; // half a turn
      }
    }
    const GameApp::StationGeometry geometry = GameApp::StationGeometryOf(&taller);
    Assert::AreEqual(15.0f, geometry.commandDeckTop.heightMeters);
    Assert::AreEqual(180.0, geometry.labBooms[0].turnDegrees);
    Assert::AreEqual(36.0f + 2.0f * 15.0f + 8.0f, GameApp::ModuleHeightMeters(ModuleKind::Command, 3, geometry));
    const BaseSnapshot base = BaseOf({{ModuleKind::Command, 3}, {ModuleKind::Lab, 1}});
    const StationPlan plan = GameApp::PlanStation(base, geometry);
    const StationPlan seed = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
    Assert::AreEqual(seed.heightMeters + 6.0f, plan.heightMeters, L"two decks 3 m taller");
    std::optional<float> capAt;
    std::optional<float> boomAt;
    for (const NeuronClient::MeshInstance& instance : GameApp::StationInstances(taller, plan, 0.0))
    {
      const std::uint32_t part = taller.parts[instance.part].partId;
      if (part == static_cast<std::uint32_t>(StationPart::CommandCap))
      {
        capAt = instance.world[7];
      }
      if (part == static_cast<std::uint32_t>(StationPart::LabBoom) && !boomAt.has_value())
      {
        boomAt = instance.world[7];
        Assert::AreEqual(-1.0f, instance.world[0], 1e-6f, L"turned half round");
      }
    }
    const float command = 44.0f; // on the keel: the base has no free site
    Assert::AreEqual(command + 36.0f + 30.0f, capAt.value_or(0.0f));
    Assert::AreEqual(command + 36.0f + 30.0f + 8.0f + 8.0f, boomAt.value_or(0.0f), L"the Lab above Command, its first boom 8 m up");
  }

  TEST_METHOD(ALeavingShipBacksOffThenItsDriveTakesItOutAtItsThrust)
  {
    // C-18, D193: at constant thrust, on a clock the screen runs SHIP_LEAVE_TIME_SCALE times fast: two seconds of
    // backing off at 0.02 g, 24 s of its own, is 56.5 m; then the drive along its nose at its kind's thrust.
    const StationPlan plan =
      GameApp::PlanStation(BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Dock, 1}}), GameApp::StationGeometryOf(&StationTable()));
    const std::array<GameApp::StationShip, 1> ships = {{{7, CommonLogic::ShipKind::Settler}}};
    const GameApp::ShipBerth berth = GameApp::PlaceShips(plan, ships).front();
    Assert::IsTrue(GameApp::LeavingBerth(berth, 0.0) == berth.world, L"It starts at its berth");
    const double backOff = 0.5 * 0.02 * 9.80665 * 24.0 * 24.0;
    Assert::AreEqual(berth.world[3] + static_cast<float>(backOff), GameApp::LeavingBerth(berth, 2.0)[3], 0.01f);
    // The settler's drive is 0.3 g: three seconds more is 36 s of its own, with the way it carries from backing off.
    const double drive = 0.5 * 0.3 * 9.80665 * 36.0 * 36.0 + 0.02 * 9.80665 * 24.0 * 36.0;
    Assert::AreEqual(berth.world[3] + static_cast<float>(backOff + drive), GameApp::LeavingBerth(berth, GameApp::SHIP_LEAVE_SECONDS)[3],
                     0.5f);
    Assert::IsTrue(GameApp::LeavingBerth(berth, 60.0) == GameApp::LeavingBerth(berth, GameApp::SHIP_LEAVE_SECONDS), L"Then the map has it");
    float last = berth.world[3];
    for (int quarter = 1; quarter <= 20; ++quarter)
    {
      const double seconds = 0.25 * static_cast<double>(quarter);
      const float out = GameApp::LeavingBerth(berth, seconds)[3];
      Assert::IsTrue(out > last, L"Ever faster, never back");
      last = out;
      Assert::AreEqual(berth.world[7], GameApp::LeavingBerth(berth, seconds)[7], 1e-3f, L"Along its arm");
    }
  }

  TEST_METHOD(TheGlideToTheDockIsACameraMoveThatFramesItsShipsLarge)
  {
    // C-18, D302: the camera goes in to the Dock and round the spire, as a camera does: its focal length is kept, so its
    // sky is the resting camera's gone round by the orbit (D307, C-22), the horizon stays where it was, and the shot's
    // middle is drawn where the station's was. The ships, at their true scale, are drawn larger than at rest, where
    // they are framed with the station in its box.
    // A station some 400 m tall, framed as a tablet frames it: in a box between its callouts, the room the whole area.
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 3},
                                                          {ModuleKind::Dock, 2},
                                                          {ModuleKind::Habitat, 2},
                                                          {ModuleKind::Shipyard, 2},
                                                          {ModuleKind::Depot, 2},
                                                          {ModuleKind::Lab, 1}}),
                                                  GameApp::StationGeometryOf(&StationTable()));
    const std::array<GameApp::StationShip, 2> ships = {{{7, CommonLogic::ShipKind::Survey, 0}, {8, CommonLogic::ShipKind::Settler, 1}}};
    const std::vector<GameApp::ShipBerth> berths = GameApp::PlaceShips(plan, ships);
    const NeuronClient::Rect box = {700.0f, 150.0f, 1300.0f, 1200.0f};
    const NeuronClient::Rect frame = {0.0f, 0.0f, 2000.0f, 1300.0f};
    const NeuronClient::Rect room = {500.0f, 100.0f, 1500.0f, 1250.0f};
    const GameApp::StationShot shot = GameApp::DockShot(plan, berths, 0.35);
    const std::optional<GameApp::StationReach> waiting = GameApp::ShipsReach(berths);
    const GameApp::StationCamera rest(plan, box, frame, waiting);
    const GameApp::StationCamera none(plan, box, frame, waiting, {shot, 0.0f, room});
    const GameApp::StationCamera dock(plan, box, frame, waiting, {shot, 1.0f, room});
    Assert::IsTrue(none.Clip() == rest.Clip() && none.Eye() == rest.Eye(), L"At no share, the camera at rest");

    const GameApp::StationSky gone = rest.Sky(GameApp::DOCK_ORBIT_RADIANS);
    const GameApp::StationSky seen = dock.Sky(0.0);
    for (std::size_t axis = 0; axis < 3; ++axis)
    {
      Assert::AreEqual(gone.basis.right[axis], seen.basis.right[axis], 1e-5f);
      Assert::AreEqual(gone.basis.up[axis], seen.basis.up[axis], 1e-5f);
      Assert::AreEqual(gone.basis.toward[axis], seen.basis.toward[axis], 1e-5f);
    }
    Assert::AreEqual(gone.focalPixels, seen.focalPixels, L"The same focal length: a move, not a zoom");
    Assert::IsTrue(gone.basis.axisOffsetPixels == seen.basis.axisOffsetPixels);
    // The limb stays because the camera goes round the spire's axis, which stands along Cradle's local vertical: the ray
    // through the horizon's pixel, from the camera at rest and gone round, dips below the plane square to the axis by the
    // horizon's depression. Were the axis ever tilted from the vertical, this would fail.
    for (const float x : {600.0f, 1000.0f, 1400.0f})
    {
      Assert::AreEqual(rest.HorizonAt(x), dock.HorizonAt(x), 1e-3f, L"The limb, 200 km below, stays");
      for (const GameApp::StationCamera* camera : {&rest, &dock})
      {
        const std::array<float, 3> ray = camera->RayAt({x, camera->HorizonAt(x)});
        Assert::AreEqual(-std::sin(GameApp::HorizonDepressionRadians()), static_cast<double>(ray[1]), 1e-4, L"On the horizon");
      }
    }
    // The ice below is lit through the camera that has gone round (ADR-073): its near-body view is the glided camera's,
    // so its terminator follows the camera's azimuth while the limb itself stays.
    const NeuronClient::NearBodyView ice = dock.NearBody();
    for (std::size_t axis = 0; axis < 3; ++axis)
    {
      Assert::AreEqual(gone.basis.right[axis], ice.right[axis], 1e-5f);
      Assert::AreEqual(gone.basis.toward[axis], ice.toward[axis], 1e-5f);
    }
    // The light stays in the world, so as seen it turns with the orbit, and the lit faces move as the camera goes round.
    const std::array<float, 3> light = {-0.5f, 0.6f, 0.62f};
    const std::array<float, 4> worldLight = rest.WorldToward(light);
    const std::array<float, 3> seenThere = dock.SeenToward(worldLight);
    const double turned =
      std::atan2(static_cast<double>(seenThere[0]), static_cast<double>(seenThere[2])) -
      std::atan2(static_cast<double>(rest.SeenToward(worldLight)[0]), static_cast<double>(rest.SeenToward(worldLight)[2]));
    Assert::IsTrue(std::abs(turned) > 0.3, L"Seen from the Dock, the light has turned with the camera");

    const NeuronClient::Point middle = rest.ScreenAt({0.0f, 0.5f * plan.heightMeters, 0.0f});
    const NeuronClient::Point shotMiddle = dock.ScreenAt(shot.target);
    Assert::AreEqual(middle.x, shotMiddle.x, 0.5f);
    Assert::AreEqual(middle.y, shotMiddle.y, 0.5f);
    Assert::IsTrue(std::abs(static_cast<double>(dock.Eye()[1]) - static_cast<double>(shot.target[1])) <
                     std::abs(rest.Eye()[1] - static_cast<double>(shot.target[1])) + 1.0,
                   L"Gone toward the Dock");

    // The settler's height on the screen, roof to belly at its middle, at rest and at the Dock: its scale where it waits.
    // Its length is seen three quarters on at the Dock, so it is foreshortened there.
    const auto drawn = [&](const GameApp::StationCamera& _camera)
    {
      const NeuronClient::MeshTransform world =
        NeuronClient::MeshThen(berths[1].world, NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, 0.35));
      const NeuronClient::Point roof = _camera.ScreenAt(NeuronClient::MeshPointAt(world, {0.0f, 17.7f, 0.0f}));
      const NeuronClient::Point belly = _camera.ScreenAt(NeuronClient::MeshPointAt(world, {0.0f, -17.7f, 0.0f}));
      return std::hypot(roof.x - belly.x, roof.y - belly.y);
    };
    // The whole of every ship stays in the room, at true scale, so a settler's 120 m out from a 55 m arm bounds the gain:
    // about twice here.
    Assert::IsTrue(drawn(dock) > 1.8f * drawn(rest), L"Larger at the Dock");
    // And every ship inside the room at the end.
    for (const GameApp::ShipBerth& berth : berths)
    {
      const NeuronClient::MeshTransform world =
        NeuronClient::MeshThen(berth.world, NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, 0.35));
      for (const float z : {-0.5f, 0.5f})
      {
        const NeuronClient::Point at =
          dock.ScreenAt(NeuronClient::MeshPointAt(world, {0.0f, 0.0f, z * GameApp::HullSizeOf(berth.hull).lengthMeters}));
        Assert::IsTrue(at.x > room.left && at.x < room.right && at.y > room.top && at.y < room.bottom, L"In the room");
        const NeuronClient::Point resting =
          rest.ScreenAt(NeuronClient::MeshPointAt(world, {0.0f, 0.0f, z * GameApp::HullSizeOf(berth.hull).lengthMeters}));
        Assert::IsTrue(resting.x >= box.left - 0.5f && resting.x <= box.right + 0.5f, L"At rest, framed with the station in its box");
      }
    }
  }
};

} // namespace GameAppTests
