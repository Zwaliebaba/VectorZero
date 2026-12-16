#include "pch.h"

#include "LightBench.h"
#include "ShieldGlow.h"
#include "StationParts.h"
#include "StationTable.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

// ADR-078: the measure of the lamps' lights that the owner runs on the tablet and the desktop, without its device.
TEST_CLASS(LightBenchTests)
{
public:
  TEST_METHOD(TheSpreadIsTheMiddleAndTheNinetyFifthByNearestRank)
  {
    Assert::IsFalse(GameApp::SpreadOf({}).has_value());
    const GameApp::LightBenchSpread five = GameApp::SpreadOf({5.0, 1.0, 3.0, 2.0, 4.0}).value_or(GameApp::LightBenchSpread{});
    Assert::AreEqual(3.0, five.median);
    Assert::AreEqual(5.0, five.percentile95);
    std::vector<double> hundred;
    hundred.reserve(100);
    for (int at = 100; at >= 1; --at)
    {
      hundred.push_back(static_cast<double>(at));
    }
    const GameApp::LightBenchSpread spread = GameApp::SpreadOf(hundred).value_or(GameApp::LightBenchSpread{});
    Assert::AreEqual(50.0, spread.median);
    Assert::AreEqual(95.0, spread.percentile95);
    Assert::AreEqual(std::size_t{100}, spread.count);
  }

  TEST_METHOD(ItDrawsTheFullStationWithEveryLampLitAndTheDockFull)
  {
    const NeuronClient::ModelTable& table = StationTable();
    const std::vector<NeuronClient::MeshInstance> instances = GameApp::LightBenchInstances(table);
    Assert::IsTrue(std::ranges::all_of(instances, [](const NeuronClient::MeshInstance& _instance) { return _instance.lamp == 1.0f; }));
    const auto count = [&](NeuronClient::StationPart _part)
    {
      return std::ranges::count_if(instances, [&](const NeuronClient::MeshInstance& _instance)
                                   { return table.parts[_instance.part].partId == static_cast<std::uint32_t>(_part); });
    };
    // Five arms with a ship at each, Command's two berths, and the seat's ship at the lock: every hull there is.
    Assert::AreEqual(std::ptrdiff_t{5}, count(NeuronClient::StationPart::DockArm));
    const std::ptrdiff_t hulls = count(NeuronClient::StationPart::Settler) + count(NeuronClient::StationPart::Trader) +
                                 count(NeuronClient::StationPart::Freighter) + count(NeuronClient::StationPart::GuardShip) +
                                 count(NeuronClient::StationPart::SurveyShip) + count(NeuronClient::StationPart::SeatShip);
    Assert::AreEqual(std::ptrdiff_t{8}, hulls);
    Assert::AreEqual(std::ptrdiff_t{4}, count(NeuronClient::StationPart::ArrayMast), L"every module at its highest");
    Assert::AreEqual(std::ptrdiff_t{6}, count(NeuronClient::StationPart::HabitatRing));
    Assert::AreEqual(std::ptrdiff_t{GameApp::SHIELD_TOP_LEVEL}, count(NeuronClient::StationPart::ShieldCoil));
  }

  TEST_METHOD(ItMeasuresAtRestAndThenTenChangesOfStation)
  {
    GameApp::LightBench bench(StationTable());
    std::size_t invalidations = 0;
    std::size_t frames = 0;
    GameApp::LightBenchReading reading;
    for (std::size_t call = 0; call < GameApp::LightBench::TotalFrames() + 5; ++call)
    {
      const GameApp::LightBenchStep step = bench.Advance(reading);
      if (step.finished)
      {
        break;
      }
      ++frames;
      invalidations += step.invalidateShadows ? 1 : 0;
      // The renderer's readings for the frame just drawn: the first make's time comes back on the third frame, a frame at
      // rest makes nothing, and a change's maps take 7 ms, read back two frames after it.
      const std::size_t drawn = call;
      reading = {};
      reading.wallMilliseconds = 16.7;
      reading.gpuMilliseconds = 4.0;
      reading.litMilliseconds = 3.0;
      reading.shadowMilliseconds = drawn == 2 ? 5.0 : 0.01;
      reading.shadowSlices = 96;
      reading.shadowBytes = 12'582'912;
      reading.lights = 3;
      if (drawn >= GameApp::LIGHT_BENCH_SETTLE_FRAMES + GameApp::LIGHT_BENCH_FRAMES)
      {
        const std::size_t into =
          (drawn - GameApp::LIGHT_BENCH_SETTLE_FRAMES - GameApp::LIGHT_BENCH_FRAMES) % GameApp::LIGHT_BENCH_CHANGE_FRAMES;
        reading.shadowMilliseconds = into == 2 ? 7.0 : 0.01;
        reading.shadowViewsMade = into == 0 ? 18 : 0;
      }
    }
    Assert::AreEqual(GameApp::LightBench::TotalFrames(), frames);
    Assert::AreEqual(GameApp::LIGHT_BENCH_CHANGES, invalidations, L"one forced re-render a change of station");
    Assert::IsTrue(bench.Finished());
    const std::string json = bench.Json({"Adapter \"X\"", 2560, 1600, true});
    Assert::IsTrue(json.find(R"("adapter": "Adapter \"X\"")") != std::string::npos);
    Assert::IsTrue(json.find(R"("firstShadowMakeMilliseconds": 5.0000)") != std::string::npos);
    Assert::IsTrue(json.find(R"("frames": 600)") != std::string::npos);
    Assert::IsTrue(json.find(R"("litPassMilliseconds": {"median":3.0000,"p95":3.0000,"count":600})") != std::string::npos);
    Assert::IsTrue(json.find(R"("stationChange": {"count": 10, "shadowViewsMade": 18)") != std::string::npos);
    Assert::IsTrue(json.find(R"("spread": {"median":7.0000,"p95":7.0000,"count":10})") != std::string::npos);
    Assert::IsTrue(json.find(R"("shadowMapBytes": 12582912)") != std::string::npos);
    Assert::IsTrue(json.find(R"j("measure": "the lamps' lights and their shadows (ADR-078, D319)")j") != std::string::npos);
    Assert::IsTrue(json.find(R"("uploadGpuMilliseconds": null, "images": 0, "folderReadMilliseconds": null)") != std::string::npos);
  }

  TEST_METHOD(TheMeasureOfTexturesSaysWhatTheTexturesCost)
  {
    // ADR-079: the same frames over parts with three images each, and what reading them, their mipmaps and their copy to
    // the GPU cost, with their memory.
    GameApp::LightBench bench(StationTable(), GameApp::LightBenchTextures{"D:\\Measure", 78, 3100.0});
    Assert::IsTrue(bench.MeasuresTextures());
    GameApp::LightBenchReading reading;
    while (!bench.Advance(reading).finished)
    {
      reading = {};
      reading.textures = 81;
      reading.textureBytes = 436'207'616;
      reading.texturePrepareMilliseconds = 2'200.0;
      reading.uploadMilliseconds = 2.5;
    }
    const std::string json = bench.Json({"Adapter", 2560, 1600, true});
    Assert::IsTrue(json.find(R"j("measure": "the parts' textures, three images on each part (ADR-079, D320)")j") != std::string::npos);
    Assert::IsTrue(json.find(R"("textures": {"count": 81, "gpuBytes": 436207616, "mipsAndUploadMemoryMilliseconds": 2200.0000, )"
                             R"("uploadGpuMilliseconds": 2.5000, "images": 78, "folderReadMilliseconds": 3100.0000, )"
                             R"("folder": "D:\\Measure"})") != std::string::npos);
  }
};

} // namespace GameAppTests
