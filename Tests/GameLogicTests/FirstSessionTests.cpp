#include "pch.h"

#include "FirstSession.h"
#include "HostedRun.h"
#include "Module.h"
#include "Order.h"
#include "PlaceView.h"
#include "RunLog.h"
#include "SeatBrief.h"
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
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

/// The first week, hosted as the client hosts it, with a scripted player at Cradle who sends its
/// orders through the run host as the base view does.
class FirstSessionBench
{
public:
  explicit FirstSessionBench(const wchar_t* _folder)
    : folder(std::filesystem::temp_directory_path() / _folder)
  {
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    std::filesystem::create_directories(folder, error);
    Assert::IsTrue(run.BeginFirstWeek(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    region = run.Brief().regions.front().region;
  }

  /// The test's own folder goes when it is done.
  void Clean()
  {
    std::error_code error;
    std::filesystem::remove_all(folder, error);
  }

  void RunTo(SimTime _at)
  {
    run.CatchUp(_at);
  }

  /// The next level of _kind at the home outpost, on _site when it is a new module.
  void Build(ModuleKind _kind, std::int32_t _site = CommonLogic::NO_SITE)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Build;
    request.recipient = region;
    request.outpost = 0;
    request.module = _kind;
    request.outpostSite = _site;
    Assert::IsTrue(run.Submit(request).has_value());
  }

  /// The region's standing answer to an unknown contact inbound becomes standing to.
  void SetStandingAnswer()
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SetStandingAnswer;
    request.recipient = region;
    request.premise = {CommonLogic::SituationKind::UnknownContactInbound, 0};
    request.response = CommonLogic::Response::StandTo;
    Assert::IsTrue(run.Submit(request).has_value());
  }

  /// Runs on, ten minutes at a time, until the seat hears that Command stands at _level.
  void RunUntilCommand(std::int32_t _level)
  {
    for (int step = 0; step < 6 * 24 * 7; ++step)
    {
      const std::span<const CommonLogic::OutpostReading> outposts = run.View().Outposts();
      if (!outposts.empty() && outposts.front().report.state.Level(ModuleKind::Command) >= _level)
      {
        return;
      }
      RunTo(run.Now() + SimDuration::Minutes(10));
    }
    Assert::Fail(L"Command never reached its level");
  }

  [[nodiscard]] std::vector<std::string> MilestoneLines() const
  {
    std::ifstream file(folder / CommonLogic::MILESTONES_FILE_NAME, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (std::size_t end = text.find("\r\n"); end != std::string::npos; end = text.find("\r\n", start))
    {
      lines.push_back(text.substr(start, end - start));
      start = end + 2;
    }
    return lines;
  }

  std::filesystem::path folder;
  GameLogic::HostedRun run;
  CommonLogic::PlaceId region;
};

} // namespace

// SA.10's acceptance (MvpPlan): D50's first session is logged the moment the run first has three
// things in flight and the seat has sent a standing answer, once, with what was in flight.
TEST_CLASS(FirstSessionTests)
{
public:
  // The standing answer first, the third thing in flight after it.
  TEST_METHOD(ThreeThingsInFlightAndAStandingAnswerAreLoggedOnce)
  {
    FirstSessionBench bench(L"VectorZeroFirstSessionTest");
    bench.RunTo(SimTime::Start() + SimDuration::Minutes(1));
    // Command 1's queue holds two: Command 2 and a Lab, and a standing answer. Two is not three.
    bench.Build(ModuleKind::Command);
    bench.Build(ModuleKind::Lab, 3);
    bench.SetStandingAnswer();
    bench.RunTo(bench.run.Now() + SimDuration::Minutes(10));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    Assert::AreEqual(std::size_t{1}, bench.MilestoneLines().size(), L"Only the header, with two things in flight");

    // Command 2 holds three: with the Lab still building, Mine 2 and a Habitat make three.
    bench.RunUntilCommand(2);
    bench.Build(ModuleKind::Mine);
    const SimTime reached = bench.run.Now();
    bench.Build(ModuleKind::Habitat, 4);
    bench.RunTo(reached + SimDuration::Hours(1));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    const std::vector<std::string> lines = bench.MilestoneLines();
    Assert::AreEqual(std::size_t{2}, lines.size());
    Assert::AreEqual(std::string(CommonLogic::MilestonesHeader()), lines[0]);
    // It is the moment the third went in: the Habitat's order, sent at Cradle, lands as it is sent.
    const std::string expected = std::string(CommonLogic::FIRST_SESSION_MILESTONE) + "," + CommonLogic::FormatRunTime(reached) + ",";
    Assert::IsTrue(lines[1].starts_with(expected), std::wstring(lines[1].begin(), lines[1].end()).c_str());
    Assert::IsTrue(lines[1].find("3 in flight; a standing answer set") != std::string::npos);
    Assert::IsTrue(lines[1].find("Lab 1") != std::string::npos && lines[1].find("Mine 2") != std::string::npos &&
                   lines[1].find("Habitat 1") != std::string::npos);

    // Written once: later writes, and a run restored from its save, add no second row.
    bench.RunTo(reached + SimDuration::Hours(3));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    Assert::IsTrue(bench.run.Restore(bench.run.SaveBytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    bench.RunTo(reached + SimDuration::Hours(4));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    Assert::AreEqual(std::size_t{2}, bench.MilestoneLines().size());
    bench.Clean();
  }

  // The milestone is the first moment both hold, in either order (ADR-038, amended): a standing
  // answer set while three things are in flight is logged at the moment it is sent.
  TEST_METHOD(AStandingAnswerSetWhileThreeAreInFlightIsLogged)
  {
    FirstSessionBench bench(L"VectorZeroFirstSessionSecondTest");
    bench.RunTo(SimTime::Start() + SimDuration::Minutes(1));
    bench.Build(ModuleKind::Command);
    bench.Build(ModuleKind::Lab, 3);
    bench.RunUntilCommand(2);
    bench.Build(ModuleKind::Mine);
    bench.Build(ModuleKind::Habitat, 4);
    bench.RunTo(bench.run.Now() + SimDuration::Minutes(1));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    Assert::AreEqual(std::size_t{1}, bench.MilestoneLines().size(), L"Three in flight, and no standing answer yet");

    const SimTime set = bench.run.Now();
    bench.SetStandingAnswer();
    bench.RunTo(set + SimDuration::Hours(1));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    const std::vector<std::string> lines = bench.MilestoneLines();
    Assert::AreEqual(std::size_t{2}, lines.size());
    const std::string expected = std::string(CommonLogic::FIRST_SESSION_MILESTONE) + "," + CommonLogic::FormatRunTime(set) + ",";
    Assert::IsTrue(lines[1].starts_with(expected), std::wstring(lines[1].begin(), lines[1].end()).c_str());
    bench.Clean();
  }

  // Once the third thing has landed, a standing answer set after it does not make the moment.
  TEST_METHOD(AStandingAnswerSetAfterTheThirdHasLandedIsNot)
  {
    FirstSessionBench bench(L"VectorZeroFirstSessionLateTest");
    bench.RunTo(SimTime::Start() + SimDuration::Minutes(1));
    bench.Build(ModuleKind::Command);
    bench.Build(ModuleKind::Lab, 3);
    bench.RunUntilCommand(2);
    bench.Build(ModuleKind::Mine);
    bench.Build(ModuleKind::Habitat, 4);
    bench.RunTo(bench.run.Now() + SimDuration::Days(1));
    bench.SetStandingAnswer();
    bench.RunTo(bench.run.Now() + SimDuration::Hours(1));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    Assert::AreEqual(std::size_t{1}, bench.MilestoneLines().size());
    bench.Clean();
  }

  TEST_METHOD(NoStandingAnswerNoFirstSession)
  {
    FirstSessionBench bench(L"VectorZeroNoFirstSessionTest");
    bench.RunTo(SimTime::Start() + SimDuration::Minutes(1));
    bench.Build(ModuleKind::Command);
    bench.Build(ModuleKind::Lab, 3);
    bench.RunUntilCommand(2);
    bench.Build(ModuleKind::Mine);
    bench.Build(ModuleKind::Habitat, 4);
    bench.RunTo(bench.run.Now() + SimDuration::Hours(1));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));
    Assert::AreEqual(std::size_t{1}, bench.MilestoneLines().size());
    bench.Clean();
  }
};

} // namespace GameLogicTests
