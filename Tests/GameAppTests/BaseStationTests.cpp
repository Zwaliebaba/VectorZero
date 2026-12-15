#include "pch.h"

#include "BaseModel.h"
#include "BaseStation.h"
#include "DrawList.h"
#include "Geometry.h"
#include "ModelTable.h"
#include "StationParts.h"
#include "StationTable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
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

// The base drawn as its station (D296, D303, Design/3DPlan.md section 3), from the README's table of parts.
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
                                                          {std::nullopt, 0}}));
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
                                                          {std::nullopt, 0}}));
    Assert::AreEqual(130.0f, plan.heightMeters);
    Assert::AreEqual(std::size_t{2}, plan.works.size());
  }

  TEST_METHOD(ASmallBodysCommandStopsAtFourSoItHasFewerCollars)
  {
    // D296: an outpost on a small body uses the same parts, shorter. Its Command stops at 4, which opens fewer sites,
    // and every site the snapshot holds is drawn, so the spire has fewer collars.
    std::vector<GameApp::BaseSite> sites = {{ModuleKind::Command, 4}, {ModuleKind::Mine, 1}};
    sites.resize(5);
    const StationPlan small = GameApp::PlanStation(BaseOf(sites));
    sites.resize(10);
    const StationPlan large = GameApp::PlanStation(BaseOf(sites));
    const auto collars = [](const StationPlan& _plan)
    {
      return static_cast<std::size_t>(std::ranges::count_if(_plan.sections, [](const GameApp::StationSection& _section)
                                                            { return _section.kind == StationSectionKind::Collar; }));
    };
    Assert::AreEqual(std::size_t{3}, collars(small));
    Assert::AreEqual(std::size_t{8}, collars(large));
    Assert::IsTrue(small.heightMeters < large.heightMeters);
  }

  TEST_METHOD(AModuleNotBuiltOrOnlyQueuedIsACollar)
  {
    BaseSnapshot base = BaseOf({{ModuleKind::Command, 1}, {ModuleKind::Habitat, 0}, {std::nullopt, 0}});
    base.queue.push_back({2, ModuleKind::Shipyard, 1});
    const StationPlan plan = GameApp::PlanStation(base);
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
                                                          {std::nullopt, 0}}));
    const std::vector<NeuronClient::MeshInstance> station = GameApp::StationInstances(StationTable(), plan, 0.0);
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
    const StationPlan plan = GameApp::PlanStation(BaseOf({{ModuleKind::Command, 2}, {ModuleKind::Habitat, 3}, {std::nullopt, 0}}));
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

  TEST_METHOD(WithNoClockItComesBackAtOnce)
  {
    GameApp::StationTurn turn;
    turn.Drag(-0.5);
    turn.Release(std::nullopt);
    Assert::AreEqual(0.0, turn.Radians());
    Assert::IsFalse(turn.Dragging());
  }
};

} // namespace GameAppTests
