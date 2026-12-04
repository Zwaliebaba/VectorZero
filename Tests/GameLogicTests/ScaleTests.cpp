#include "pch.h"

#include "LightDelay.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "ScaleLoads.h"
#include "SimTime.h"
#include "Universe.h"
#include "Vec2.h"
#include "World.h"

#include <chrono>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261204;
constexpr std::uint64_t STREAM = 8;

/// Advances _universe to _target and writes to the test log how long it took and what it cost.
/// The figures for ADR-009 are read from this line in CI's test results.
void MeasureTo(GameLogic::Universe& _universe, SimTime _target, std::string_view _label)
{
  const std::uint64_t messagesBefore = _universe.Truth().MessagesSent();
  const std::uint64_t eventsBefore = _universe.EventsFired();
  const auto start = std::chrono::steady_clock::now();
  Assert::IsTrue(_universe.AdvanceTo(_target));
  const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
  const std::size_t saveBytes = _universe.Save().Bytes().size();
  const std::string line =
    std::format("S3.8 {}: {:.3f} s; {} events; {} messages; save {} bytes", _label, elapsed.count(), _universe.EventsFired() - eventsBefore,
                _universe.Truth().MessagesSent() - messagesBefore, saveBytes);
  Logger::WriteMessage(line.c_str());
}

} // namespace

// MvpPlan S3.8: what sensing costs. Time is logged, not asserted: the target is for x64 Release, and
// CI builds Debug.
TEST_CLASS(ScaleTests)
{
public:
  // Fourteen days of the MVP scenario caught up in one call, as after a fortnight away.
  TEST_METHOD(AFortnightOfTheMvpScenarioIsCaughtUp)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddFortnightOfTraffic(desk, SEED, STREAM + 1);
    MeasureTo(desk.universe, SimTime::Start() + SimDuration::Days(14), "MVP scenario, 14 days");

    // The raids were seen, and the seat heard of them.
    Assert::IsTrue(desk.universe.Truth().MessagesSent() > 0);
    Assert::IsFalse(desk.universe.View(desk.seat).Tracks().empty());
  }

  // The sweep's shortcuts for docked forces (ADR-009) change nothing it sees. At moments when every
  // sensor has just swept, what each holds in view is what solving every force on its own gives, to
  // the bit, through raids docked, in flight and arrived.
  TEST_METHOD(TheSweepsShortcutsChangeNothingItSees)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddFortnightOfTraffic(desk, SEED, STREAM + 1);
    GameLogic::Universe& universe = desk.universe;
    const GameLogic::World& world = universe.Truth();

    std::size_t held = 0;
    for (const std::int64_t hours : {6, 30, 75, 150, 250, 330})
    {
      const SimTime at = SimTime::Start() + SimDuration::Hours(hours);
      Assert::IsTrue(universe.AdvanceTo(at));
      for (std::size_t sensorIndex = 0; sensorIndex < world.SensorCount(); ++sensorIndex)
      {
        const GameLogic::Sensor& sensor = world.SensorAt(CommonLogic::SensorId{static_cast<std::uint16_t>(sensorIndex)});
        const CommonLogic::Vec2 sensorMeters = universe.System().BodyPositionAt(sensor.body, at.InSeconds());
        auto seen = sensor.inView.begin();
        for (std::size_t forceIndex = 0; forceIndex < world.ForceCount(); ++forceIndex)
        {
          const CommonLogic::ForceId force{static_cast<std::uint16_t>(forceIndex)};
          if (world.ForceAt(force).empire == sensor.empire)
          {
            continue;
          }
          const CommonLogic::LightDeparture departure = CommonLogic::RetardedPosition(
            sensorMeters, at, [&world, force](double _timeSeconds) { return world.ForcePositionAt(force, _timeSeconds); },
            universe.DelayScaleHundredths());
          const GameLogic::ForceState state = world.ForceStateAt(force, departure.emitted.InSeconds());
          const double reachMeters = CommonLogic::ReachMeters(sensor.reach, state.brightness);
          const bool visible = reachMeters > 0.0 && CommonLogic::Distance(sensorMeters, state.positionMeters) <= reachMeters;

          const bool inView = seen != sensor.inView.end() && seen->force == force;
          Assert::AreEqual(visible, inView);
          if (inView)
          {
            Assert::IsTrue(seen->lastSeen.lightLeft == departure.emitted);
            Assert::AreEqual(state.positionMeters.x, seen->lastSeen.positionMeters.x);
            Assert::AreEqual(state.positionMeters.y, seen->lastSeen.positionMeters.y);
            ++seen;
            ++held;
          }
        }
      }
    }
    Assert::IsTrue(held > 0);
  }

  // The neighborhood for one simulated minute: enough to keep it built and running in CI. Its day
  // is measured by hand (ADR-009); a fortnight of it takes over an hour.
  TEST_METHOD(ANeighborhoodRunsAndSurvivesASave)
  {
    GameLogic::Universe universe = GameLogic::MakeNeighborhood(SEED, STREAM);
    MeasureTo(universe, SimTime::Start() + SimDuration::Minutes(1), "neighborhood, 1 minute");
    Assert::IsTrue(universe.Truth().MessagesSent() > 0);

    NeuronCore::SaveArchive written = universe.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    const std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    Assert::AreEqual(universe.StateHash(), loaded.has_value() ? loaded->StateHash() : 0);
  }
};

} // namespace GameLogicTests
