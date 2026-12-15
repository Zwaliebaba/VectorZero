#include "pch.h"

#include "DrawList.h"
#include "FrameStats.h"
#include "MeshView.h"
#include "ModelTable.h"
#include "StationParts.h"
#include "StationSpike.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::StationPace;
using GameApp::StationSpike;
using NeuronClient::BatchKind;
using NeuronClient::InputEvent;
using NeuronClient::InputKind;
using NeuronClient::StationPart;

namespace GameAppTests
{

namespace
{

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

constexpr std::int64_t FRAME_MILLISECONDS = 16;

struct Box
{
  std::array<float, 3> low;
  std::array<float, 3> high;
};

// The boxes of the 26 parts of the baked table, to a tenth of a metre, in the order of their numbers.
constexpr std::array<Box, 26> PART_BOXES = {{
  {{-47.0f, 0.2f, -14.9f}, {47.0f, 44.0f, 14.9f}},     {{-8.3f, 0.0f, -9.5f}, {8.3f, 20.0f, 9.5f}},
  {{4.5f, 1.0f, -7.7f}, {23.1f, 19.9f, 7.7f}},         {{-20.8f, 0.0f, -20.8f}, {20.8f, 3.0f, 20.8f}},
  {{-20.9f, -0.3f, -21.5f}, {20.9f, 42.3f, 20.9f}},    {{-26.2f, 0.0f, -38.0f}, {26.2f, 13.0f, 38.0f}},
  {{-10.0f, 0.0f, -10.0f}, {10.0f, 12.0f, 10.0f}},     {{9.0f, 0.1f, -2.5f}, {55.0f, 11.9f, 2.5f}},
  {{-44.0f, 0.0f, -26.0f}, {44.0f, 36.0f, 36.4f}},     {{-44.0f, 0.0f, -19.1f}, {44.0f, 12.0f, 19.1f}},
  {{-22.0f, 0.0f, -19.1f}, {22.0f, 15.2f, 19.1f}},     {{-13.0f, 0.0f, -13.0f}, {13.0f, 24.0f, 13.0f}},
  {{-38.0f, -4.5f, -4.5f}, {53.0f, 4.5f, 4.5f}},       {{-4.2f, 0.0f, -8.0f}, {16.9f, 24.2f, 8.0f}},
  {{-7.1f, -0.1f, -4.5f}, {7.1f, 40.0f, 4.6f}},        {{-16.4f, 0.0f, -16.3f}, {16.4f, 14.0f, 16.3f}},
  {{-31.9f, -0.4f, -31.9f}, {31.9f, 20.4f, 31.9f}},    {{-140.0f, -25.0f, -140.0f}, {140.0f, 625.0f, 140.0f}},
  {{-130.3f, -3.0f, -132.2f}, {130.5f, 3.0f, 132.2f}}, {{-5.0f, -7.4f, -15.0f}, {5.0f, 7.4f, 15.0f}},
  {{-20.7f, -10.5f, -22.5f}, {20.7f, 10.5f, 22.5f}},   {{-14.4f, -11.5f, -30.0f}, {14.4f, 11.5f, 30.0f}},
  {{-19.0f, -5.5f, -55.0f}, {19.0f, 5.5f, 55.0f}},     {{-17.7f, -17.7f, -60.0f}, {17.7f, 17.7f, 60.0f}},
  {{-15.0f, -10.0f, -40.0f}, {15.0f, 12.1f, 40.0f}},   {{-17.4f, -9.0f, -25.0f}, {17.4f, 9.0f, 25.0f}},
}};

// Where the modules of the full station stand (Tools/StationModels/README.md, section 4).
constexpr float DOCK_FOOT_METERS = 44.0f + 60.0f + 132.0f + 78.0f;
constexpr float COMMAND_FOOT_METERS = DOCK_FOOT_METERS + 60.0f;
constexpr float ARRAY_FOOT_METERS = COMMAND_FOOT_METERS + 92.0f + 24.0f;
constexpr std::size_t STATION_PARTS = 52; // 46 of the station, a ship at each of five arms and the seat's at the lock
constexpr std::size_t SHIELD_PARTS = 1;   // the glow's capsule (C-21)

/// A table with every part as a box of its size and nothing to draw: the view reads only the parts. They are laid
/// in the reverse of their numbers, since a part is found by its number and not by where it lies.
[[nodiscard]] NeuronClient::ModelTable BoxedParts()
{
  NeuronClient::ModelTable table;
  for (std::size_t number = PART_BOXES.size(); number-- > 0;)
  {
    NeuronClient::ModelPart part;
    part.partId = static_cast<std::uint32_t>(number);
    part.indexCount = 36;
    part.boundsMin = PART_BOXES[number].low;
    part.boundsMax = PART_BOXES[number].high;
    table.parts.push_back(part);
  }
  return table;
}

/// How many times the part _part is in _station.
[[nodiscard]] std::size_t CountOf(const NeuronClient::ModelTable& _table, std::span<const NeuronClient::MeshInstance> _station,
                                  StationPart _part)
{
  return static_cast<std::size_t>(
    std::ranges::count_if(_station, [&](const NeuronClient::MeshInstance& _instance)
                          { return _table.parts[_instance.part].partId == static_cast<std::uint32_t>(_part); }));
}

/// The instances of _part in _station, in the order they were placed.
[[nodiscard]] std::vector<NeuronClient::MeshInstance> InstancesOf(const NeuronClient::ModelTable& _table,
                                                                  std::span<const NeuronClient::MeshInstance> _station, StationPart _part)
{
  std::vector<NeuronClient::MeshInstance> found;
  std::ranges::copy_if(_station, std::back_inserter(found), [&](const NeuronClient::MeshInstance& _instance)
                       { return _table.parts[_instance.part].partId == static_cast<std::uint32_t>(_part); });
  return found;
}

[[nodiscard]] InputEvent Number(std::uint8_t _digit)
{
  InputEvent event;
  event.kind = InputKind::KeyDown;
  event.key = NeuronClient::Key::Number;
  event.number = _digit;
  return event;
}

/// The view over a tablet's frame, a frame at a time, 16 ms apart.
struct Bench
{
  bool Frame(std::span<const InputEvent> _input = {})
  {
    now += FRAME_MILLISECONDS;
    draw.Clear();
    ui.Begin({{2'560.0f, 1'600.0f}, {10.0, true}, _input}, draw);
    pace = spike.Show(ui, ui.Bounds(), table, stats, false, now);
    ui.End();
    return pace != StationPace::Rest;
  }
  bool Press(std::uint8_t _digit)
  {
    const std::array<InputEvent, 1> input = {Number(_digit)};
    return Frame(input);
  }
  /// Frames until the view asks for no more; how many it took, or nothing if it never rested.
  [[nodiscard]] std::optional<int> FramesToRest()
  {
    for (int frames = 1; frames <= 1'000; ++frames)
    {
      if (!Frame())
      {
        return frames;
      }
    }
    return std::nullopt;
  }

  NeuronClient::ModelTable table = BoxedParts();
  NeuronClient::Ui ui{FakeMeasure};
  NeuronClient::DrawList draw;
  StationSpike spike;
  GameApp::FrameStats stats;
  std::int64_t now = 1'000;
  StationPace pace = StationPace::Display;
};

} // namespace

// ADR-072: the developer view of the station's spike, behind --station.
TEST_CLASS(StationSpikeTests)
{
public:
  TEST_METHOD(TheStationIsTheFullOneOfTheModelsTable)
  {
    // Tools/StationModels/README.md, section 4: every module at its highest level, each on the ones below it.
    const NeuronClient::ModelTable table = BoxedParts();
    const std::vector<NeuronClient::MeshInstance> station = GameApp::BuildStation(table, 0.0, 1.0f, false);
    Assert::AreEqual(STATION_PARTS, station.size());
    const auto count = [&](StationPart _part) { return CountOf(table, station, _part); };
    Assert::AreEqual(std::size_t{1}, count(StationPart::Keel));
    Assert::AreEqual(std::size_t{3}, count(StationPart::DepotTier));
    Assert::AreEqual(std::size_t{6}, count(StationPart::DepotTank));
    Assert::AreEqual(std::size_t{2}, count(StationPart::ShipyardEnd));
    Assert::AreEqual(std::size_t{3}, count(StationPart::ShipyardBay));
    Assert::AreEqual(std::size_t{6}, count(StationPart::HabitatRing));
    Assert::AreEqual(std::size_t{5}, count(StationPart::DockHub));
    Assert::AreEqual(std::size_t{5}, count(StationPart::DockArm));
    Assert::AreEqual(std::size_t{1}, count(StationPart::CommandCore));
    Assert::AreEqual(std::size_t{4}, count(StationPart::CommandDeck));
    Assert::AreEqual(std::size_t{1}, count(StationPart::CommandCap));
    Assert::AreEqual(std::size_t{1}, count(StationPart::LabCore));
    Assert::AreEqual(std::size_t{3}, count(StationPart::LabBoom));
    Assert::AreEqual(std::size_t{4}, count(StationPart::ArrayMast));
    Assert::AreEqual(std::size_t{1}, count(StationPart::ArrayTip));
    Assert::AreEqual(std::size_t{0}, count(StationPart::Collar) + count(StationPart::BuildFrame) + count(StationPart::ShieldField));

    const auto foot = [&](StationPart _part, std::size_t _which)
    { return NeuronClient::MeshPointAt(InstancesOf(table, station, _part).at(_which).world, {0.0f, 0.0f, 0.0f}); };
    Assert::AreEqual(0.0f, foot(StationPart::Keel, 0)[1], 1e-3f);
    Assert::AreEqual(44.0f, foot(StationPart::DepotTier, 0)[1], 1e-3f, L"The Depot stands on the keel");
    Assert::AreEqual(84.0f, foot(StationPart::DepotTier, 2)[1], 1e-3f);
    Assert::AreEqual(104.0f, foot(StationPart::ShipyardEnd, 0)[1], 1e-3f);
    Assert::AreEqual(104.0f + 3.0f + 126.0f, foot(StationPart::ShipyardEnd, 1)[1], 1e-3f, L"The far spider closes the third bay");
    Assert::AreEqual(236.0f + 13.0f * 5.0f, foot(StationPart::HabitatRing, 5)[1], 1e-3f);
    Assert::AreEqual(DOCK_FOOT_METERS + 48.0f, foot(StationPart::DockArm, 0)[1], 1e-3f, L"The first arm is the topmost");
    Assert::AreEqual(DOCK_FOOT_METERS, foot(StationPart::DockArm, 4)[1], 1e-3f);
    Assert::AreEqual(COMMAND_FOOT_METERS, foot(StationPart::CommandCore, 0)[1], 1e-3f);
    Assert::AreEqual(COMMAND_FOOT_METERS + 84.0f, foot(StationPart::CommandCap, 0)[1], 1e-3f);
    Assert::AreEqual(ARRAY_FOOT_METERS + 96.0f, foot(StationPart::ArrayTip, 0)[1], 1e-3f);
    Assert::AreEqual(StationSpike::STATION_METERS, ARRAY_FOOT_METERS + 136.0f, 1e-3f, L"626 m from the keel's foot to the mast's head");

    // A turn about the spire is counter-clockwise from above: it carries +X toward -Z. The second arm stands opposite
    // the first, the second tier a sixth of a turn on, and the second mast a quarter.
    const auto reach = [&](StationPart _part, std::size_t _which)
    { return NeuronClient::MeshPointAt(InstancesOf(table, station, _part).at(_which).world, {10.0f, 0.0f, 0.0f}); };
    Assert::AreEqual(10.0f, reach(StationPart::DockArm, 0)[0], 1e-3f);
    Assert::AreEqual(-10.0f, reach(StationPart::DockArm, 1)[0], 1e-3f);
    Assert::AreEqual(5.0f, reach(StationPart::DepotTier, 1)[0], 1e-3f);
    Assert::AreEqual(-8.6603f, reach(StationPart::DepotTier, 1)[2], 1e-3f);
    Assert::AreEqual(-10.0f, reach(StationPart::ArrayMast, 1)[2], 1e-3f);
    Assert::AreEqual(-10.0f, reach(StationPart::DepotTank, 1)[0], 1e-3f, L"A tier's second tank is on its other side");

    for (const NeuronClient::MeshInstance& instance : station)
    {
      Assert::AreEqual(1.0f, instance.lamp, 1e-6f, L"Brought up, every lamp is full");
    }
  }

  TEST_METHOD(AShipWaitsAtEachArmWithItsNoseOutAndTheSeatsAtTheLock)
  {
    const NeuronClient::ModelTable table = BoxedParts();
    const std::vector<NeuronClient::MeshInstance> station = GameApp::BuildStation(table, 0.0, 0.0f, false);
    const std::array<StationPart, 5> docked = {StationPart::SurveyShip, StationPart::GuardShip, StationPart::Freighter, StationPart::Trader,
                                               StationPart::Settler};
    for (std::size_t arm = 0; arm < docked.size(); ++arm)
    {
      const std::vector<NeuronClient::MeshInstance> ships = InstancesOf(table, station, docked[arm]);
      Assert::AreEqual(std::size_t{1}, ships.size());
      // A hull's nose is its own -Z and its tail +Z: the tail is at the berth, 55 m out and 6 m up the arm.
      const Box& box = PART_BOXES[static_cast<std::size_t>(docked[arm])];
      const std::array<float, 3> nose = NeuronClient::MeshPointAt(ships.front().world, {0.0f, 0.0f, box.low[2]});
      const std::array<float, 3> tail = NeuronClient::MeshPointAt(ships.front().world, {0.0f, 0.0f, box.high[2]});
      const float side = arm % 2 == 0 ? 1.0f : -1.0f;
      Assert::AreEqual(55.0f * side, tail[0], 1e-2f, L"The arms stand to one side and the other in turn");
      Assert::AreEqual(0.0f, tail[2], 1e-2f);
      Assert::AreEqual(DOCK_FOOT_METERS + 12.0f * static_cast<float>(4 - arm) + 6.0f, tail[1], 1e-2f);
      Assert::IsTrue(nose[0] * side > tail[0] * side + 40.0f, L"The nose points out along the arm");
      Assert::AreEqual(0.0f, ships.front().lamp, 1e-6f, L"Dark, no lamp is lit");
    }

    // The seat's ship at Command's lock, on the face toward +Z: nose up the spire, belly to the lock.
    const std::vector<NeuronClient::MeshInstance> seat = InstancesOf(table, station, StationPart::SeatShip);
    Assert::AreEqual(std::size_t{1}, seat.size());
    const std::array<float, 3> middle = NeuronClient::MeshPointAt(seat.front().world, {0.0f, 0.0f, 0.0f});
    const std::array<float, 3> nose = NeuronClient::MeshPointAt(seat.front().world, {0.0f, 0.0f, -15.0f});
    const std::array<float, 3> belly = NeuronClient::MeshPointAt(seat.front().world, {0.0f, -7.4f, 0.0f});
    Assert::AreEqual(COMMAND_FOOT_METERS + 15.0f, middle[1], 1e-2f);
    Assert::AreEqual(15.0f, nose[1] - middle[1], 1e-2f, L"Its nose is up the spire");
    Assert::AreEqual(37.0f, belly[2], 1e-2f, L"Its belly is a metre off the lock's face, 36 m from the axis");
    Assert::IsTrue(middle[2] > belly[2]);
  }

  TEST_METHOD(TheShieldIsStretchedToTheStationAndHasNoLamp)
  {
    // C-21: the Shield is its glow's capsule alone, and the lattice's hoops are not placed.
    const NeuronClient::ModelTable table = BoxedParts();
    const std::vector<NeuronClient::MeshInstance> station = GameApp::BuildStation(table, 0.0, 1.0f, true);
    Assert::AreEqual(STATION_PARTS + SHIELD_PARTS, station.size());
    const std::vector<NeuronClient::MeshInstance> field = InstancesOf(table, station, StationPart::ShieldField);
    Assert::AreEqual(std::size_t{1}, field.size());
    Assert::AreEqual(std::size_t{0}, CountOf(table, station, StationPart::ShieldHoop));

    // The capsule is made for 600 m: stretched along the spire and no other way, so it stays 280 m across and its
    // head is as far above the mast's head as it was above the 600 m station's.
    const float stretch = StationSpike::STATION_METERS / 600.0f;
    const std::array<float, 3> head = NeuronClient::MeshPointAt(field.front().world, {140.0f, 625.0f, -140.0f});
    Assert::AreEqual(140.0f, head[0], 1e-3f);
    Assert::AreEqual(625.0f * stretch, head[1], 1e-2f);
    Assert::AreEqual(-140.0f, head[2], 1e-3f);
    Assert::AreEqual(0.0f, field.front().lamp, 1e-6f, L"The Shield has no lamp");
  }

  TEST_METHOD(TurningTurnsEveryPartAboutTheAxis)
  {
    const NeuronClient::ModelTable table = BoxedParts();
    const std::vector<NeuronClient::MeshInstance> still = GameApp::BuildStation(table, 0.0, 0.0f, true);
    const std::vector<NeuronClient::MeshInstance> turned = GameApp::BuildStation(table, 1.0, 0.0f, true);
    Assert::AreEqual(still.size(), turned.size());
    for (std::size_t index = 0; index < still.size(); ++index)
    {
      const std::array<float, 3> before = NeuronClient::MeshPointAt(still[index].world, {3.0f, 5.0f, 7.0f});
      const std::array<float, 3> after = NeuronClient::MeshPointAt(turned[index].world, {3.0f, 5.0f, 7.0f});
      Assert::AreEqual(before[1], after[1], 1e-3f, L"A turn about the axis moves nothing up or down");
      Assert::AreEqual(std::hypot(before[0], before[2]), std::hypot(after[0], after[2]), 1e-2f, L"nor nearer the axis or farther");
    }
  }

  TEST_METHOD(TheStationIsDrawnAfterTheBodyAndBeforeTheInterface)
  {
    Bench bench;
    static_cast<void>(bench.Frame());
    const std::vector<NeuronClient::Batch>& batches = bench.draw.Batches();
    const auto kind = [](BatchKind _kind) { return [_kind](const NeuronClient::Batch& _batch) { return _batch.kind == _kind; }; };
    const auto body = std::ranges::find_if(batches, kind(BatchKind::Surfaces));
    const auto station = std::ranges::find_if(batches, kind(BatchKind::Meshes));
    const auto words = std::ranges::find_if(batches, kind(BatchKind::Text));
    const auto shapes = std::ranges::find_if(batches, kind(BatchKind::Shapes));
    Assert::IsTrue(body != batches.end() && station != batches.end() && words != batches.end() && shapes != batches.end());
    Assert::IsTrue(body < station, L"Cradle's disc first");
    Assert::IsTrue(station < words && station < shapes, L"then the station, under every panel, button and word");
    Assert::AreEqual(std::ptrdiff_t{1}, std::ranges::count_if(batches, kind(BatchKind::Meshes)));
    Assert::AreEqual(std::size_t{1}, bench.draw.MeshPasses().size());
    Assert::AreEqual(STATION_PARTS, bench.draw.Meshes().size());

    // Every part is inside the view and between its near and far planes, so none is cut.
    const NeuronClient::MeshPass& pass = bench.draw.MeshPasses().front();
    for (const NeuronClient::MeshInstance& instance : bench.draw.Meshes())
    {
      const NeuronClient::ModelPart& part = bench.table.parts[instance.part];
      for (const std::array<float, 3>& corner : {part.boundsMin, part.boundsMax})
      {
        const std::array<float, 4> at = NeuronClient::MeshClipAt(pass.scene.clip, NeuronClient::MeshPointAt(instance.world, corner));
        Assert::IsTrue(at[3] > 0.0f && at[2] > 0.0f && at[2] < 1.0f);
        Assert::IsTrue(std::abs(at[0]) < 1.0f && std::abs(at[1]) < 1.0f);
      }
    }
  }

  TEST_METHOD(LeftAloneItStopsDrawing)
  {
    // 3DPlan.md, section 6: the view draws when something changes and stops when it settles. The frames after the
    // last change are the few the GPU's times take to come back.
    Bench bench;
    const std::optional<int> opening = bench.FramesToRest();
    Assert::IsTrue(opening.has_value() && opening.value_or(0) <= static_cast<int>(StationSpike::SETTLE_FRAMES) + 1);
    Assert::IsFalse(bench.Frame(), L"At rest, a frame asked for by something else asks for none after it");
    Assert::IsFalse(bench.spike.Turning());
    Assert::IsFalse(bench.spike.Lit());
  }

  TEST_METHOD(BroughtUpTheLampsClimbAndThenItRests)
  {
    Bench bench;
    static_cast<void>(bench.FramesToRest());
    Assert::IsTrue(bench.Press(1), L"A change asks for the next frame");
    Assert::IsTrue(bench.spike.Lit());
    static_cast<void>(bench.Frame());
    const float early = bench.spike.LampShare();
    Assert::IsTrue(early > 0.0f && early < 1.0f, L"The light climbs; it does not jump");
    const float atCommand = std::ranges::max(bench.draw.Meshes(), {}, &NeuronClient::MeshInstance::lamp).lamp;
    const float atTheEnds = std::ranges::min(bench.draw.Meshes(), {}, &NeuronClient::MeshInstance::lamp).lamp;
    Assert::IsTrue(atCommand > atTheEnds, L"Command is lit before the keel and the mast's head");

    const std::optional<int> frames = bench.FramesToRest();
    Assert::IsTrue(frames.has_value(), L"Once the lamps are full the view rests");
    Assert::AreEqual(1.0f, bench.spike.LampShare(), 1e-6f);
    // 1.5 s at 16 ms a frame, and the few frames after.
    Assert::IsTrue(frames.value_or(0) > 80 && frames.value_or(0) < 110);

    Assert::IsTrue(bench.Press(1));
    Assert::IsFalse(bench.spike.Lit());
    Assert::IsTrue(bench.FramesToRest().has_value());
    Assert::AreEqual(0.0f, bench.spike.LampShare(), 1e-6f);
  }

  TEST_METHOD(TurningDrawsEveryFrameUntilStopped)
  {
    Bench bench;
    static_cast<void>(bench.FramesToRest());
    Assert::IsTrue(bench.Press(2));
    Assert::IsTrue(bench.spike.Turning());
    const double first = bench.spike.TurnRadians();
    for (int frame = 0; frame < 50; ++frame)
    {
      Assert::IsTrue(bench.Frame(), L"A turning station asks for every frame");
    }
    Assert::IsTrue(bench.spike.TurnRadians() > first + 0.2, L"20 degrees a second, for most of a second");
    Assert::IsTrue(bench.Press(2));
    Assert::IsFalse(bench.spike.Turning());
    const double stopped = bench.spike.TurnRadians();
    Assert::IsTrue(bench.FramesToRest().has_value());
    Assert::AreEqual(stopped, bench.spike.TurnRadians(), 1e-12, L"Stopped, it stays as it was turned");

    // A drag across turns it by hand, and Q and E by a step.
    InputEvent drag;
    drag.kind = InputKind::Pan;
    drag.delta = {256.0f, 0.0f};
    const std::array<InputEvent, 1> dragged = {drag};
    static_cast<void>(bench.Frame(dragged));
    Assert::AreEqual(stopped + 0.1 * 3.14159265358979, bench.spike.TurnRadians(), 1e-6, L"A tenth of the width is a tenth of half a turn");
    InputEvent step;
    step.kind = InputKind::KeyDown;
    step.key = NeuronClient::Key::Q;
    const std::array<InputEvent, 1> stepped = {step};
    const double before = bench.spike.TurnRadians();
    static_cast<void>(bench.Frame(stepped));
    Assert::IsTrue(bench.spike.TurnRadians() < before);
  }

  TEST_METHOD(HiddenTheStationIsNotDrawnAndTheRestIs)
  {
    Bench bench;
    static_cast<void>(bench.Press(3));
    Assert::IsFalse(bench.spike.StationShown());
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.draw.MeshPasses().empty(), L"No pass: the frame's cost without the station");
    Assert::IsTrue(
      std::ranges::any_of(bench.draw.Batches(), [](const NeuronClient::Batch& _batch) { return _batch.kind == BatchKind::Surfaces; }));
    static_cast<void>(bench.Press(3));
    static_cast<void>(bench.Frame());
    Assert::AreEqual(std::size_t{1}, bench.draw.MeshPasses().size());

    // Key 5 draws the Shield round it, in the same pass.
    static_cast<void>(bench.Press(5));
    Assert::IsTrue(bench.spike.ShieldShown());
    static_cast<void>(bench.Frame());
    Assert::AreEqual(std::size_t{1}, bench.draw.MeshPasses().size());
    Assert::AreEqual(STATION_PARTS + SHIELD_PARTS, bench.draw.Meshes().size());
  }

  TEST_METHOD(AMeasureCountsItsFramesAndSaysWhatItFound)
  {
    Bench bench;
    static_cast<void>(bench.FramesToRest());
    bench.stats.cpuMilliseconds = 2.0;
    bench.stats.gpuMilliseconds = 4.0;
    bench.stats.meshGpuMilliseconds = 1.0;
    Assert::IsTrue(bench.Press(4));
    Assert::IsTrue(bench.spike.Measuring());
    // The frames it lets pass first are not counted, whatever they cost.
    bench.stats.cpuMilliseconds = 50.0;
    for (std::uint32_t frame = 0; frame < StationSpike::MEASURE_WARM_FRAMES; ++frame)
    {
      Assert::IsTrue(bench.Frame(), L"A measure draws every frame, at rest too");
    }
    bench.stats.cpuMilliseconds = 2.0;
    for (std::uint32_t frame = 0; frame + 1 < StationSpike::MEASURE_FRAMES; ++frame)
    {
      Assert::IsTrue(bench.Frame());
      Assert::IsFalse(bench.spike.TakeMeasureLine().has_value());
    }
    bench.stats.meshGpuMilliseconds = 3.0;
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.spike.Measuring());

    Assert::AreEqual(std::size_t{1}, bench.spike.Measures().size());
    const GameApp::SpikeMeasure& measure = bench.spike.Measures().front();
    Assert::AreEqual(StationSpike::MEASURE_FRAMES, measure.frames);
    Assert::IsFalse(measure.lit || measure.turning || measure.multisampled);
    Assert::IsTrue(measure.stationShown);
    Assert::AreEqual(2.0, measure.cpuMeanMilliseconds, 1e-9);
    Assert::AreEqual(2.0, measure.cpuMostMilliseconds, 1e-9);
    Assert::AreEqual(4.0, measure.frameGpuMeanMilliseconds.value_or(0.0), 1e-9);
    Assert::AreEqual(1.0 + 2.0 / StationSpike::MEASURE_FRAMES, measure.passGpuMeanMilliseconds.value_or(0.0), 1e-9);
    Assert::AreEqual(3.0, measure.passGpuMostMilliseconds.value_or(0.0), 1e-9);

    const std::wstring line = bench.spike.TakeMeasureLine().value_or(std::wstring());
    Assert::IsTrue(line.starts_with(L"Vector:Zero station measure: at rest, dark, station drawn, MSAA off:"));
    Assert::IsTrue(line.find(L"station pass GPU mean 1.017 ms, most 3.000 ms") != std::wstring::npos);
    Assert::IsFalse(bench.spike.TakeMeasureLine().has_value(), L"The line is given once");
    Assert::IsTrue(bench.FramesToRest().has_value(), L"After a measure the view rests again");

    // Where the queue cannot time itself, a measure still counts the CPU and says the rest is not known.
    bench.stats.gpuMilliseconds.reset();
    bench.stats.meshGpuMilliseconds.reset();
    static_cast<void>(bench.Press(4));
    while (bench.spike.Measuring())
    {
      static_cast<void>(bench.Frame());
    }
    Assert::IsFalse(bench.spike.Measures().back().passGpuMeanMilliseconds.has_value());
    Assert::IsTrue(bench.spike.LogLine(bench.stats).starts_with(L"Vector:Zero station: pass GPU - ms"));
  }

  TEST_METHOD(WithTheShieldDrawnItDriftsAtFifteenFramesASecondAndOtherwiseRests)
  {
    // D306: while a built Shield is on screen the view is drawn about fifteen times a second, for its drift, and
    // never rests; without it, or with the station hidden, it rests as before.
    Bench bench;
    static_cast<void>(bench.FramesToRest());
    Assert::IsTrue(bench.Press(5));
    Assert::IsTrue(bench.pace == StationPace::Display, L"The change itself is drawn at the display's pace");
    for (std::uint32_t frame = 0; frame < StationSpike::SETTLE_FRAMES; ++frame)
    {
      static_cast<void>(bench.Frame());
    }
    for (int frame = 0; frame < 100; ++frame)
    {
      bench.now += 50; // a fifteenth of a second apart, less the 16 ms Frame adds
      Assert::IsTrue(bench.Frame(), L"The Shield's drift never rests");
      Assert::IsTrue(bench.pace == StationPace::ShieldDrift);
    }
    Assert::IsTrue(bench.spike.ShieldOnScreen());
    Assert::AreEqual(1.0 / 15.0, GameApp::SecondsToNextFrame(bench.pace).value_or(0.0), 1e-12);

    // The plasma drifts with the clock: the scene carries the seconds since the bench opened.
    const float drifted = bench.draw.MeshPasses().front().scene.glowField[3];
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.draw.MeshPasses().front().scene.glowField[3] > drifted);

    // Hidden with the station, the Shield is off screen and the view rests.
    static_cast<void>(bench.Press(3));
    Assert::IsTrue(bench.FramesToRest().has_value());
    Assert::IsFalse(bench.spike.ShieldOnScreen());
    static_cast<void>(bench.Press(3));
    Assert::IsFalse(bench.FramesToRest().has_value(), L"Shown again, it drifts again");

    // With no Shield the view rests.
    static_cast<void>(bench.Press(5));
    Assert::IsTrue(bench.FramesToRest().has_value());
  }

  TEST_METHOD(AStrikeIsDrawnEveryFrameForASecondAndThenTheDriftResumes)
  {
    Bench bench;
    // With no Shield drawn there is nothing to strike.
    static_cast<void>(bench.Press(6));
    Assert::IsFalse(bench.spike.Struck());
    Assert::IsTrue(bench.FramesToRest().has_value());

    static_cast<void>(bench.Press(5));
    static_cast<void>(bench.Press(6));
    Assert::IsTrue(bench.spike.Struck());
    Assert::IsTrue(bench.pace == StationPace::Display);
    const std::array<float, 4> struck = bench.draw.MeshPasses().front().scene.glowStrike;
    Assert::AreEqual(0.0f, struck[3], 1e-6f, L"The strike is sent as it lands");
    Assert::AreEqual(140.0f, std::hypot(struck[0], struck[2]), 1e-2f, L"on the capsule, 140 m from the axis");
    Assert::IsTrue(struck[2] > 0.0f, L"on the side toward the camera");

    // A second at 16 ms a frame, every frame drawn, the strike older in each.
    float last = struck[3];
    while (bench.spike.Struck())
    {
      Assert::IsTrue(bench.Frame());
      Assert::IsTrue(bench.pace == StationPace::Display);
      const float since = bench.draw.MeshPasses().front().scene.glowStrike[3];
      Assert::IsTrue(since < 0.0f || since > last);
      last = since < 0.0f ? last : since;
    }
    Assert::IsTrue(last > 0.95f && last < 1.0f, L"It lasts a second");
    for (std::uint32_t frame = 0; frame < StationSpike::SETTLE_FRAMES; ++frame)
    {
      static_cast<void>(bench.Frame());
    }
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.pace == StationPace::ShieldDrift, L"Then the drift's pace again");
    Assert::IsTrue(bench.draw.MeshPasses().front().scene.glowStrike[3] < 0.0f, L"and no strike is sent");

    // The next strike lands at another place.
    static_cast<void>(bench.Press(6));
    const std::array<float, 4> next = bench.draw.MeshPasses().front().scene.glowStrike;
    Assert::IsTrue(std::abs(next[1] - struck[1]) > 50.0f);
  }
};

} // namespace GameAppTests
