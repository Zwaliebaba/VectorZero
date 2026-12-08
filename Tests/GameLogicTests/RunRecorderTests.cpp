#include "pch.h"

#include "Catalogue.h"
#include "HostedRun.h"
#include "Ids.h"
#include "Order.h"
#include "RaidPlan.h"
#include "RulersDesk.h"
#include "RunLog.h"
#include "RunRecorder.h"
#include "SimTime.h"
#include "Tuning.h"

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
using CommonLogic::SimTime;
using GameLogic::HostedRun;

namespace GameLogicTests
{

namespace
{

/// Every disagreement, in one message for a failing assertion.
[[nodiscard]] std::wstring Listed(const std::vector<std::string>& _found)
{
  std::wstring text;
  for (const std::string& line : _found)
  {
    text.append(line.begin(), line.end());
    text += L"; ";
  }
  return text;
}

[[nodiscard]] std::size_t LinesIn(const std::filesystem::path& _path)
{
  std::ifstream file(_path, std::ios::binary);
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  std::size_t lines = 0;
  for (std::size_t at = text.find("\r\n"); at != std::string::npos; at = text.find("\r\n", at + 2))
  {
    ++lines;
  }
  return lines;
}

/// A run folder of its own, empty.
[[nodiscard]] std::filesystem::path FreshFolder(const wchar_t* _name)
{
  const std::filesystem::path folder = std::filesystem::temp_directory_path() / _name;
  std::error_code error;
  std::filesystem::remove_all(folder, error);
  std::filesystem::create_directories(folder, error);
  return folder;
}

} // namespace

// MvpPlan S4.9b (ADR-019): Events.log, Choices.csv and Beliefs.log filled from a real run.
TEST_CLASS(RunRecorderTests)
{
public:
  // "A generated run produces all four files, and Disagreements finds none": the generated
  // fortnight for four days, with one choice made in person during a visit.
  TEST_METHOD(AGeneratedRunsLogsAgree)
  {
    HostedRun run;
    run.CatchUp(SimTime::Start() + SimDuration::Days(1));
    CommonLogic::OrderRequest standing;
    standing.kind = CommonLogic::OrderKind::SetStandingAnswer;
    standing.recipient = run.Brief().regions[2].region;
    standing.response = CommonLogic::Response::Shadow;
    Assert::IsTrue(run.Submit(standing).has_value());
    run.CatchUp(SimTime::Start() + SimDuration::Days(4));

    CommonLogic::RunLogs logs = run.Recorded();
    Assert::IsTrue(!logs.events.empty() && !logs.beliefs.empty());
    std::size_t inPerson = 0;
    std::size_t byDoctrine = 0;
    for (const CommonLogic::ChoiceRecord& choice : logs.choices)
    {
      ++(choice.maker == CommonLogic::ChoiceMaker::InPerson ? inPerson : byDoctrine);
    }
    Assert::AreEqual(std::size_t{1}, inPerson);
    Assert::IsTrue(byDoctrine > 0, L"the fortnight's raids are answered by doctrine within four days");

    // The client writes Visits.csv; here a visit stands round the choice made in person.
    CommonLogic::VisitRecord visit;
    visit.visit = 1;
    visit.start = SimTime::Start() + SimDuration::Days(1) - SimDuration::Minutes(5);
    visit.end = SimTime::Start() + SimDuration::Days(1) + SimDuration::Minutes(5);
    visit.delayScaleHundredths = logs.delayScaleHundredths;
    logs.visits.push_back(visit);
    const std::vector<std::string> found = CommonLogic::Disagreements(logs);
    Assert::IsTrue(found.empty(), Listed(found).c_str());
  }

  // The files are the records' lines after a header, and a second write appends only what is new.
  TEST_METHOD(TheLogsAreWrittenToTheRunFolder)
  {
    const std::filesystem::path folder = FreshFolder(L"VectorZeroLogsTest");
    HostedRun run;
    run.CatchUp(SimTime::Start() + SimDuration::Days(2));
    Assert::IsTrue(run.WriteLogs(folder));
    run.CatchUp(SimTime::Start() + SimDuration::Days(3));
    Assert::IsTrue(run.WriteLogs(folder));

    const CommonLogic::RunLogs& logs = run.Recorded();
    Assert::AreEqual(logs.events.size() + 1, LinesIn(folder / GameLogic::EVENTS_FILE_NAME));
    Assert::AreEqual(logs.beliefs.size() + 1, LinesIn(folder / GameLogic::BELIEFS_FILE_NAME));
    Assert::AreEqual(logs.choices.size() + 1, LinesIn(folder / GameLogic::CHOICES_FILE_NAME));
    std::error_code error;
    std::filesystem::remove_all(folder, error);
  }

  // A run restored from its save goes on numbering its events after the last in Events.log.
  TEST_METHOD(EventsGoOnCountingAcrossARestart)
  {
    const std::filesystem::path folder = FreshFolder(L"VectorZeroRestartLogsTest");
    HostedRun first;
    first.CatchUp(SimTime::Start() + SimDuration::Days(1));
    Assert::IsTrue(first.WriteLogs(folder));
    const std::uint64_t lastId = first.Recorded().events.back().id;

    HostedRun restored;
    Assert::IsTrue(restored.Restore(first.SaveBytes(), first.DelayScaleHundredths()));
    restored.CatchUp(SimTime::Start() + SimDuration::Days(2));
    Assert::IsTrue(restored.WriteLogs(folder));
    Assert::IsTrue(restored.Recorded().events.front().id > lastId);
    std::error_code error;
    std::filesystem::remove_all(folder, error);
  }

  // The recorder reads the run and changes nothing in it.
  TEST_METHOD(RecordingChangesNothingInTheRun)
  {
    const auto build = []()
    {
      GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM);
      GameLogic::AddConvoys(desk);
      static_cast<void>(GameLogic::ApplyRaidPlan(desk, GameLogic::GenerateRaidPlan(desk, GameLogic::HOSTED_RUN_SEED)));
      return desk;
    };
    GameLogic::RulersDesk watched = build();
    GameLogic::RulersDesk alone = build();
    GameLogic::RunRecorder recorder(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS,
                                    CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Arden),
                                    watched.universe.Truth().MessagesSent(), {}, {});
    watched.universe.SetRecorder(&recorder);
    Assert::IsTrue(watched.universe.AdvanceTo(SimTime::Start() + SimDuration::Days(3)));
    Assert::IsTrue(alone.universe.AdvanceTo(SimTime::Start() + SimDuration::Days(3)));
    Assert::IsTrue(watched.universe.Save().Bytes() == alone.universe.Save().Bytes());
    Assert::IsFalse(recorder.Released().events.empty());
  }
};

} // namespace GameLogicTests
