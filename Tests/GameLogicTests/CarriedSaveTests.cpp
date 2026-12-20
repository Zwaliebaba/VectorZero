#include "pch.h"

#include "FirstWeek.h"
#include "Ground.h"
#include "HostedRun.h"
#include "RunLog.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "StageASave.h"
#include "Tuning.h"
#include "Universe.h"
#include "World.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using GameLogic::FirstWeekTime;

namespace GameLogicTests
{

namespace
{

constexpr std::size_t FORMAT_OFFSET = 4;

/// The fixture's bytes, as the run file carries them.
[[nodiscard]] std::vector<std::byte> StageABytes()
{
  std::vector<std::byte> bytes;
  bytes.reserve(STAGE_A_SAVE.size());
  for (const std::uint8_t value : STAGE_A_SAVE)
  {
    bytes.push_back(static_cast<std::byte>(value));
  }
  return bytes;
}

[[nodiscard]] std::optional<GameLogic::Universe> Load(std::vector<std::byte> _bytes)
{
  auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  return GameLogic::Universe::Load(reader);
}

} // namespace

// SB.2's acceptance (MvpPlan 2.2; D142, D155, D237): B's build carries the player's own stage-A run
// forward. The fixture is a format-13 save of a first week on day 7, written by the build stage A's
// format was fixed at.
TEST_CLASS(CarriedSaveTests)
{
public:
  // Lifted, it saves as format 15, and loads again to the same state. B's own state started empty, so
  // B kept every byte; station work's outposts hold one module of each kind, so each outpost gains the
  // count of its works beyond the first, and each queued build its site (D392, ADR-084). The home gains
  // the first expedition's ground, its first step and its report of it (C-58, ADR-086).
  TEST_METHOD(AStageASaveIsLiftedIntoFormat15)
  {
    const std::vector<std::byte> stageA = StageABytes();
    Assert::IsTrue(stageA[FORMAT_OFFSET] == std::byte{13});
    const std::optional<GameLogic::Universe> lifted = Load(stageA);
    if (!lifted.has_value())
    {
      Assert::Fail(L"The build refused stage A's save");
      return;
    }
    Assert::AreEqual(GameLogic::STAGE_A_UNIVERSE_FORMAT, lifted->LoadedFormat());
    Assert::IsTrue(lifted->Now() == FirstWeekTime(7, 19), L"it resumes where it was saved");

    std::size_t builds = 0;
    std::size_t grounds = 0;
    for (const GameLogic::Outpost& outpost : lifted->Outposts())
    {
      Assert::IsTrue(outpost.Extras().empty());
      grounds += outpost.GroundOf() != nullptr ? 1 : 0;
      builds += outpost.Queue().size();
      for (const GameLogic::QueuedBuild& build : outpost.Queue())
      {
        Assert::IsTrue(build.site == outpost.BuildSite(build.kind, std::nullopt), L"each build on its kind's site");
      }
    }
    const std::vector<std::byte> saved = lifted->Save().Bytes();
    Assert::IsTrue(saved[FORMAT_OFFSET] == std::byte{15});
    Assert::AreEqual(std::size_t{1}, grounds, L"the home alone stands on its ground");
    Assert::IsTrue(saved.size() > stageA.size() + lifted->Outposts().size() * (8 + 1) + builds);

    const std::optional<GameLogic::Universe> again = Load(saved);
    if (!again.has_value())
    {
      Assert::Fail(L"The build refused its own save");
      return;
    }
    Assert::AreEqual(GameLogic::UNIVERSE_FORMAT, again->LoadedFormat());
    Assert::AreEqual(lifted->StateHash(), again->StateHash());
    Assert::IsTrue(again->Save().Bytes() == saved);
  }

  // C-57's acceptance (Station-Work 7.4): a format-14 save loads to the same state as it had. Stage A's
  // save, marked as format 14, is one, since B extended format 14 only at its end. Its rates are those
  // the lift gives (C-59): each works on its field, on a day's run.
  TEST_METHOD(AFormat14SaveLoadsToTheSameStateAndRates)
  {
    std::vector<std::byte> format14 = StageABytes();
    format14[FORMAT_OFFSET] = std::byte{14};
    const std::optional<GameLogic::Universe> fourteen = Load(format14);
    const std::optional<GameLogic::Universe> thirteen = Load(StageABytes());
    if (!fourteen.has_value() || !thirteen.has_value())
    {
      Assert::Fail(L"The build refused a format-14 save");
      return;
    }
    Assert::AreEqual(std::uint32_t{14}, fourteen->LoadedFormat());
    Assert::AreEqual(thirteen->StateHash(), fourteen->StateHash());
    Assert::IsTrue(fourteen->Save().Bytes() == thirteen->Save().Bytes());
    for (std::size_t index = 0; index < fourteen->Outposts().size(); ++index)
    {
      const GameLogic::Outpost& outpost = fourteen->Outposts()[index];
      Assert::IsTrue(outpost == thirteen->Outposts()[index]);
      const std::vector<GameLogic::Share>& shares = fourteen->Truth().SettlementAt(outpost.SettlementOf()).shares;
      Assert::AreEqual(std::size_t{3}, shares.size());
      const GameLogic::Ground* const ground = outpost.GroundOf();
      const auto made = [&](CommonLogic::ModuleKind _kind, std::int64_t _plain)
      {
        if (ground == nullptr)
        {
          return _plain;
        }
        const GameLogic::WorksPlacement& placed = *ground->PlacementAt(outpost.BuildSite(_kind, std::nullopt));
        Assert::AreEqual(CommonLogic::LIFTED_RUN, placed.run);
        const std::int64_t richness = ground->SteppedRichnessThousandths(placed.field, GameLogic::GoodOf(_kind));
        return (_plain * richness * CommonLogic::RUN_RATE_THOUSANDTHS[CommonLogic::LIFTED_RUN] + 500'000) / 1'000'000;
      };
      Assert::AreEqual(
        made(CommonLogic::ModuleKind::Mine, CommonLogic::MineMaterialsPerDayTenths(outpost.Level(CommonLogic::ModuleKind::Mine))),
        shares[0].ratePerDayTenths);
      Assert::AreEqual(made(CommonLogic::ModuleKind::IceWorks,
                            CommonLogic::IceWorksPropellantPerDayTenths(outpost.Level(CommonLogic::ModuleKind::IceWorks))),
                       shares[1].ratePerDayTenths);
    }
  }

  // From the lifted run, running straight to a time, and running part way, saving, loading and
  // catching up to it, give the same state (ADR-005).
  TEST_METHOD(ALiftedRunRunsOnAsItWouldHaveUnsaved)
  {
    std::optional<GameLogic::Universe> lifted = Load(StageABytes());
    if (!lifted.has_value())
    {
      Assert::Fail(L"B's build refused stage A's save");
      return;
    }
    GameLogic::Universe straight = *lifted;
    static_cast<void>(straight.AdvanceTo(FirstWeekTime(10, 12)));

    GameLogic::Universe partway = *lifted;
    static_cast<void>(partway.AdvanceTo(FirstWeekTime(8, 7)));
    std::optional<GameLogic::Universe> resumed = Load(partway.Save().Bytes());
    if (!resumed.has_value())
    {
      Assert::Fail(L"B's build refused its own save");
      return;
    }
    static_cast<void>(resumed->AdvanceTo(FirstWeekTime(10, 12)));
    Assert::AreEqual(straight.StateHash(), resumed->StateHash());
  }

  // Only the formats the build reads load: stage A's, B's and its own. The formats either side are
  // refused.
  TEST_METHOD(TheFormatsEitherSideAreRefused)
  {
    for (const std::byte format : {std::byte{12}, std::byte{16}})
    {
      std::vector<std::byte> bytes = StageABytes();
      bytes[FORMAT_OFFSET] = format;
      Assert::IsFalse(Load(std::move(bytes)).has_value());
    }
  }

  // SB.10 by SB.2's rule: A's save planned no raid on the colony, so the lifted run gains B's, waiting
  // at the base to leave for Marrow at 10:00 on day 24; restored again from its own save, it has it
  // once.
  TEST_METHOD(ALiftedRunGainsTheRaidOnTheColony)
  {
    const auto colonyRaids = [](const std::vector<std::byte>& _bytes)
    {
      auto reader = NeuronCore::SaveArchive::ForReading(_bytes);
      const std::optional<GameLogic::Universe> universe = GameLogic::Universe::Load(reader);
      if (!universe.has_value())
      {
        throw std::logic_error("The save was refused.");
      }
      const GameLogic::World& world = universe->Truth();
      const std::optional<CommonLogic::BodyId> marrow = universe->System().FindBody("Marrow");
      std::size_t count = 0;
      for (std::size_t index = 0; index < world.ForceCount(); ++index)
      {
        const GameLogic::Force& force = world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(index)});
        if (force.empire == GameLogic::RAIDER_EMPIRE && force.flight.has_value() && force.flight->to == marrow &&
            force.flight->departure == FirstWeekTime(CommonLogic::COLONY_RAID_LAUNCH_DAY, CommonLogic::COLONY_RAID_LAUNCH_HOUR) &&
            force.strengthPoints == CommonLogic::COLONY_RAID_STRENGTH_POINTS)
        {
          ++count;
        }
      }
      return count;
    };
    Assert::AreEqual(std::size_t{0}, colonyRaids(StageABytes()));

    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Restore(StageABytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    const std::vector<std::byte> lifted = run.SaveBytes();
    Assert::AreEqual(std::size_t{1}, colonyRaids(lifted));
    Assert::IsTrue(run.Restore(lifted, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::AreEqual(std::size_t{1}, colonyRaids(run.SaveBytes()));
  }

  // The run host lifts it as a run of the first week, says it was lifted, and logs the pause it is
  // given as a row of Milestones.csv (D155). A run of B's own format is not lifted.
  TEST_METHOD(TheRunHostLiftsItAndLogsThePause)
  {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroCarriedSaveTest";
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    std::filesystem::create_directories(folder, error);

    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Restore(StageABytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(run.RestoredFromStageA());
    Assert::IsTrue(run.Now() == FirstWeekTime(7, 19));
    // A carried run keeps stage A's Valen, without Splint (ADR-063).
    Assert::IsTrue(run.Brief().system == CommonLogic::SystemKind::Valen);
    run.NoteMilestone(
      {std::string(CommonLogic::BUILD_PAUSE_MILESTONE), run.Now(), "paused from 2026-12-14T19:00:00+01:00 to 2027-01-04T08:00:00+01:00"});
    Assert::IsTrue(run.WriteLogs(folder));
    std::ifstream file(folder / CommonLogic::MILESTONES_FILE_NAME, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const std::string row = std::string(CommonLogic::BUILD_PAUSE_MILESTONE) + "," +
                            CommonLogic::FormatRunTime(run.Now(), CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Valen)) +
                            ",paused from 2026-12-14T19:00:00+01:00 to 2027-01-04T08:00:00+01:00\r\n";
    Assert::IsTrue(text.find(row) != std::string::npos, std::wstring(text.begin(), text.end()).c_str());
    file.close();

    const std::vector<std::byte> own = run.SaveBytes();
    Assert::IsTrue(run.Restore(own, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsFalse(run.RestoredFromStageA());
    std::filesystem::remove_all(folder, error);
  }
};

} // namespace GameLogicTests
