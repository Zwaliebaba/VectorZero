#include "pch.h"

#include "FirstWeek.h"
#include "HostedRun.h"
#include "RunLog.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "StageASave.h"
#include "Tuning.h"
#include "Universe.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <optional>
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
  // Lifted, it saves as format 14 with no other byte changed, since B's own state starts empty, and
  // loads again to the same state.
  TEST_METHOD(AStageASaveIsLiftedIntoFormat14)
  {
    const std::vector<std::byte> stageA = StageABytes();
    Assert::IsTrue(stageA[FORMAT_OFFSET] == std::byte{13});
    const std::optional<GameLogic::Universe> lifted = Load(stageA);
    if (!lifted.has_value())
    {
      Assert::Fail(L"B's build refused stage A's save");
      return;
    }
    Assert::AreEqual(GameLogic::STAGE_A_UNIVERSE_FORMAT, lifted->LoadedFormat());
    Assert::IsTrue(lifted->Now() == FirstWeekTime(7, 19), L"it resumes where it was saved");

    const std::vector<std::byte> saved = lifted->Save().Bytes();
    std::vector<std::byte> expected = stageA;
    expected[FORMAT_OFFSET] = std::byte{14};
    Assert::IsTrue(saved == expected);

    const std::optional<GameLogic::Universe> again = Load(saved);
    if (!again.has_value())
    {
      Assert::Fail(L"B's build refused its own save");
      return;
    }
    Assert::AreEqual(GameLogic::UNIVERSE_FORMAT, again->LoadedFormat());
    Assert::AreEqual(lifted->StateHash(), again->StateHash());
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

  // Only the two formats B reads load: stage A's and its own. The formats either side are refused.
  TEST_METHOD(TheFormatsEitherSideAreRefused)
  {
    for (const std::byte format : {std::byte{12}, std::byte{15}})
    {
      std::vector<std::byte> bytes = StageABytes();
      bytes[FORMAT_OFFSET] = format;
      Assert::IsFalse(Load(std::move(bytes)).has_value());
    }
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
