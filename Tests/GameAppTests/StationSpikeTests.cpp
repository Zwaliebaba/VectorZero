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
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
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

constexpr float SECTION_METERS = 40.0f;
constexpr std::int64_t FRAME_MILLISECONDS = 16;

/// A table with the five plain parts as boxes of their sizes and nothing to draw: the view reads only the parts.
[[nodiscard]] NeuronClient::ModelTable PlainParts()
{
  NeuronClient::ModelTable table;
  const auto add = [&table](StationPart _part, std::array<float, 3> _low, std::array<float, 3> _high)
  {
    NeuronClient::ModelPart part;
    part.partId = static_cast<std::uint32_t>(_part);
    part.indexCount = 36;
    part.boundsMin = _low;
    part.boundsMax = _high;
    table.parts.push_back(part);
  };
  // Not in the order of their ids: a part is found by its id.
  add(StationPart::Dart, {-9.0f, -3.0f, -20.0f}, {9.0f, 5.0f, 20.0f});
  add(StationPart::Section, {-18.0f, 0.0f, -18.0f}, {18.0f, SECTION_METERS, 18.0f});
  add(StationPart::Tank, {-7.0f, 0.0f, -7.0f}, {7.0f, 30.0f, 7.0f});
  add(StationPart::TrussArm, {0.0f, -4.0f, -4.0f}, {81.0f, 4.0f, 4.0f});
  add(StationPart::Collar, {-24.0f, 0.0f, -24.0f}, {24.0f, 6.0f, 24.0f});
  return table;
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
    const bool another = spike.Show(ui, ui.Bounds(), table, stats, false, now);
    ui.End();
    return another;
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

  NeuronClient::ModelTable table = PlainParts();
  NeuronClient::Ui ui{FakeMeasure};
  NeuronClient::DrawList draw;
  StationSpike spike;
  GameApp::FrameStats stats;
  std::int64_t now = 1'000;
};

} // namespace

// ADR-072: the developer view of the station's spike, behind --station.
TEST_CLASS(StationSpikeTests)
{
public:
  TEST_METHOD(TheSpireIsTenSectionsOneOnAnother)
  {
    const NeuronClient::ModelTable table = PlainParts();
    const std::size_t section = table.Find(static_cast<std::uint32_t>(StationPart::Section)).value_or(table.parts.size());
    const std::vector<NeuronClient::MeshInstance> spire = GameApp::BuildSpire(table, 0.0, 1.0f);

    std::vector<float> bases;
    std::array<std::size_t, 5> counts = {};
    for (const NeuronClient::MeshInstance& instance : spire)
    {
      Assert::IsTrue(instance.part < table.parts.size());
      ++counts[table.parts[instance.part].partId];
      if (instance.part == section)
      {
        const std::array<float, 3> base = NeuronClient::MeshPointAt(instance.world, {0.0f, 0.0f, 0.0f});
        Assert::AreEqual(0.0f, base[0], 1e-4f, L"A section stands on the axis");
        Assert::AreEqual(0.0f, base[2], 1e-4f);
        bases.push_back(base[1]);
      }
      Assert::AreEqual(1.0f, instance.lamp, 1e-6f, L"Brought up, every lamp is full");
    }
    Assert::AreEqual(StationSpike::SECTION_COUNT, bases.size());
    std::ranges::sort(bases);
    for (std::size_t index = 0; index < bases.size(); ++index)
    {
      Assert::AreEqual(SECTION_METERS * static_cast<float>(index), bases[index], 1e-3f, L"Each stands on the one below");
    }
    Assert::AreEqual(std::size_t{4}, counts[static_cast<std::size_t>(StationPart::Tank)]);
    Assert::AreEqual(std::size_t{6}, counts[static_cast<std::size_t>(StationPart::TrussArm)], L"Four arms, a keel and a mast");
    Assert::AreEqual(std::size_t{2}, counts[static_cast<std::size_t>(StationPart::Collar)]);
    Assert::AreEqual(std::size_t{2}, counts[static_cast<std::size_t>(StationPart::Dart)]);
  }

  TEST_METHOD(AShipWaitsAtAnArmsTipWithItsNoseOut)
  {
    const NeuronClient::ModelTable table = PlainParts();
    const std::size_t dart = table.Find(static_cast<std::uint32_t>(StationPart::Dart)).value_or(table.parts.size());
    int ships = 0;
    for (const NeuronClient::MeshInstance& instance : GameApp::BuildSpire(table, 0.0, 0.0f))
    {
      if (instance.part != dart)
      {
        continue;
      }
      ++ships;
      // A dart's nose is its own -Z, and its tail +Z.
      const std::array<float, 3> nose = NeuronClient::MeshPointAt(instance.world, {0.0f, 0.0f, -20.0f});
      const std::array<float, 3> tail = NeuronClient::MeshPointAt(instance.world, {0.0f, 0.0f, 20.0f});
      Assert::IsTrue(std::hypot(nose[0], nose[2]) > std::hypot(tail[0], tail[2]) + 39.0f, L"The nose points away from the spire");
      Assert::IsTrue(std::hypot(tail[0], tail[2]) > 18.0f + 81.0f * 0.9f, L"The ship is clear of the arm it waits at");
      Assert::AreEqual(0.0f, instance.lamp, 1e-6f, L"Dark, no lamp is lit");
    }
    Assert::AreEqual(2, ships);
  }

  TEST_METHOD(TurningTurnsEveryPartAboutTheAxis)
  {
    const NeuronClient::ModelTable table = PlainParts();
    const std::vector<NeuronClient::MeshInstance> still = GameApp::BuildSpire(table, 0.0, 0.0f);
    const std::vector<NeuronClient::MeshInstance> turned = GameApp::BuildSpire(table, 1.0, 0.0f);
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
    Assert::AreEqual(std::size_t{24}, bench.draw.Meshes().size());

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
    Assert::IsTrue(atCommand > atTheEnds, L"Command is lit before the keel and the mast");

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
};

} // namespace GameAppTests
