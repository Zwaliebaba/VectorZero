#include "pch.h"

#include "ChamberlainHint.h"
#include "HostedRun.h"
#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "RunLog.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Valen.h"

#include <algorithm>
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
using CommonLogic::ChamberlainHint;
using CommonLogic::HintKind;
using CommonLogic::HintPoint;
using CommonLogic::ModuleKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

/// The first week, hosted as the client hosts it, with a newcomer at Cradle who reads nothing but
/// the chamberlain's hints and does what each shown hint points at, as a tap on it would open.
class NewcomerBench
{
public:
  explicit NewcomerBench(const wchar_t* _folder)
    : folder(std::filesystem::temp_directory_path() / _folder),
      system(CommonLogic::MakeValen())
  {
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    std::filesystem::create_directories(folder, error);
    Assert::IsTrue(run.BeginFirstWeek(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    region = run.Brief().regions.front().region;
  }

  void Clean()
  {
    std::error_code error;
    std::filesystem::remove_all(folder, error);
  }

  [[nodiscard]] std::vector<ChamberlainHint> Shown() const
  {
    return CommonLogic::ChamberlainHintsAt(run.View(), system, run.Now());
  }

  [[nodiscard]] bool IsShown(HintKind _kind) const
  {
    const std::vector<ChamberlainHint> shown = Shown();
    return std::ranges::any_of(shown, [_kind](const ChamberlainHint& _hint) { return _hint.kind == _kind; });
  }

  /// Does what each shown hint points at, and records what it saw. Nothing else is ever sent.
  void Act()
  {
    for (const ChamberlainHint& hint : Shown())
    {
      seen.push_back(hint.kind);
      CommonLogic::OrderRequest request;
      request.recipient = region;
      switch (hint.point)
      {
      case HintPoint::Module:
        request.kind = CommonLogic::OrderKind::Build;
        request.module = hint.module;
        request.outpostSite = hint.site;
        break;
      case HintPoint::Ship:
        request.kind = CommonLogic::OrderKind::BuildShip;
        request.shipKind = hint.shipKind;
        break;
      case HintPoint::Send:
        request.kind = CommonLogic::OrderKind::SendShip;
        request.ship = hint.ship;
        request.site = hint.to;
        request.errand = CommonLogic::ShipErrand::Survey;
        break;
      case HintPoint::Standing:
        request.kind = CommonLogic::OrderKind::SetStandingAnswer;
        request.recipient = hint.region;
        request.premise = {hint.situationKind, 0};
        request.response = CommonLogic::Response::StandTo;
        break;
      case HintPoint::Research:
        request.kind = CommonLogic::OrderKind::StartResearch;
        request.research = hint.research;
        break;
      case HintPoint::Situation:
      case HintPoint::ShipQueue:
      case HintPoint::Contact:
        // Nothing to send: it waits, or looks.
        continue;
      }
      Assert::IsTrue(run.Submit(request).has_value(), L"A hint pointed at an order the run refused");
    }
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

  [[nodiscard]] bool Saw(HintKind _kind) const
  {
    return std::ranges::find(seen, _kind) != seen.end();
  }

  std::filesystem::path folder;
  CommonLogic::StarSystem system;
  GameLogic::HostedRun run;
  CommonLogic::PlaceId region;
  std::vector<HintKind> seen;
};

} // namespace

// SA.7's acceptance (MvpPlan): a newcomer who does only what the shown hints point at reaches D50's
// first session, three things in flight and a standing answer, and the run writes its milestone.
TEST_CLASS(ChamberlainHintTests)
{
public:
  TEST_METHOD(ANewcomerOnTheHintsReachesTheFirstSession)
  {
    NewcomerBench bench(L"VectorZeroNewcomerTest");
    std::optional<SimTime> reached;
    for (int step = 0; step < 6 * 12 && !reached.has_value(); ++step)
    {
      bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(1));
      Assert::IsTrue(bench.Shown().size() <= CommonLogic::MAX_SHOWN_HINTS);
      bench.Act();
      bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(9));
      Assert::IsTrue(bench.run.WriteLogs(bench.folder));
      if (bench.MilestoneLines().size() > 1)
      {
        reached = bench.run.Now();
      }
    }
    Assert::IsTrue(reached.has_value(), L"The newcomer never reached the first session");
    // On the first morning, within the first sitting (D184).
    Assert::IsTrue(reached.value_or(SimTime::Start() + SimDuration::Hours(2)) < SimTime::Start() + SimDuration::Hours(2));
    const std::vector<std::string> lines = bench.MilestoneLines();
    Assert::AreEqual(std::size_t{2}, lines.size());
    Assert::IsTrue(lines[1].starts_with(CommonLogic::FIRST_SESSION_MILESTONE));
    Assert::IsTrue(lines[1].find("a standing answer set") != std::string::npos);
    // D190: the research step's two items, the second waiting behind the first, and the survey
    // ship's flight make the three.
    Assert::IsTrue(lines[1].find("Research: Settler ship") != std::string::npos);
    Assert::IsTrue(lines[1].find("Research: Guard ship, waiting") != std::string::npos);
    Assert::IsTrue(lines[1].find("Survey ship flying to Veil") != std::string::npos);
    // D192, amended: what is next week, named as what follows the first survey.
    Assert::IsTrue(lines[1].find("then: survey ship on to Marrow, after Veil is heard") != std::string::npos);
    // It went through D184's steps on the way, in D184's order, as the hints gave them.
    const std::vector<HintKind> order = {HintKind::FirstBuild, HintKind::SurveyShip, HintKind::Array,
                                         HintKind::Lab,        HintKind::Research,   HintKind::StandingAnswer};
    std::size_t at = 0;
    for (const HintKind kind : bench.seen)
    {
      if (at < order.size() && kind == order[at])
      {
        ++at;
      }
    }
    Assert::AreEqual(order.size(), at, L"D184's steps, in D184's order");
    const std::string measured = "SA.7: a newcomer on the hints reaches D50's first session " +
                                 CommonLogic::FormatDuration(reached.value_or(SimTime::Start()) - SimTime::Start()) + " after the start; " +
                                 lines[1];
    Logger::WriteMessage(measured.c_str());
    bench.Clean();
  }

  // D192: once the survey of the first body is heard, the survey ship goes on to the next, Marrow.
  // The flight is the planner's, not a figure: D195 moves the bodies, and the hint follows them.
  TEST_METHOD(TheSurveyShipGoesOnToMarrowOnceItsFirstSurveyIsHeard)
  {
    NewcomerBench bench(L"VectorZeroOnwardTest");
    const std::optional<CommonLogic::BodyId> marrow = bench.system.FindBody("Marrow");
    Assert::IsTrue(marrow.has_value());
    std::optional<SimTime> sent;
    for (int step = 0; step < 6 * 24 && !sent.has_value(); ++step)
    {
      bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(10));
      for (const ChamberlainHint& hint : bench.Shown())
      {
        if (hint.kind == HintKind::SurveyOnward)
        {
          Assert::IsFalse(bench.run.View().Surveys().empty(), L"Only once the first survey is heard");
          Assert::IsTrue(hint.to == marrow.value_or(CommonLogic::BodyId{}));
          sent = bench.run.Now();
        }
      }
      bench.Act();
    }
    Assert::IsTrue(sent.has_value(), L"No onward survey within a day");
    bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(1));
    Assert::IsFalse(bench.IsShown(HintKind::SurveyOnward), L"It leaves once the ship is sent");
    std::optional<SimTime> lands;
    for (const CommonLogic::ShipReport& ship : bench.run.View().Outposts().front().report.fleet)
    {
      if (ship.kind == CommonLogic::ShipKind::Survey && ship.status == CommonLogic::ShipStatus::Flying && ship.to == marrow)
      {
        lands = ship.ends;
      }
    }
    Assert::IsTrue(lands.has_value(), L"The survey ship flies to Marrow");
    const std::string measured =
      "D192: the survey ship sent on to Marrow " + CommonLogic::FormatDuration(sent.value_or(SimTime::Start()) - SimTime::Start()) +
      " after the start, landing " + CommonLogic::FormatDuration(lands.value_or(SimTime::Start()) - SimTime::Start()) + " after the start";
    Logger::WriteMessage(measured.c_str());
    bench.Clean();
  }

  TEST_METHOD(TheFirstHintIsTheFirstBuildAndLeavesOnceDone)
  {
    NewcomerBench bench(L"VectorZeroFirstHintTest");
    bench.run.CatchUp(SimTime::Start() + SimDuration::Minutes(1));
    std::vector<ChamberlainHint> shown = bench.Shown();
    Assert::AreEqual(std::size_t{1}, shown.size());
    Assert::IsTrue(shown.front().kind == HintKind::FirstBuild && shown.front().module == ModuleKind::Mine);
    bench.Act();
    shown = bench.Shown();
    Assert::IsTrue(shown.front().kind == HintKind::FirstBuild && shown.front().module == ModuleKind::Shipyard);
    Assert::IsTrue(shown.front().site != CommonLogic::NO_SITE);
    bench.Act();
    Assert::IsFalse(bench.IsShown(HintKind::FirstBuild));
    // Canceling the builds does not bring it back: the orders were sent.
    CommonLogic::OrderRequest cancel;
    cancel.kind = CommonLogic::OrderKind::CancelBuild;
    cancel.recipient = bench.region;
    cancel.module = ModuleKind::Shipyard;
    Assert::IsTrue(bench.run.Submit(cancel).has_value());
    bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(1));
    Assert::IsFalse(bench.IsShown(HintKind::FirstBuild));
    bench.Clean();
  }

  // Hints hold no state of their own: a run restored from its save shows the same ones, and one
  // that has left does not come back.
  TEST_METHOD(HintsSurviveSaveAndRestore)
  {
    NewcomerBench bench(L"VectorZeroHintSaveTest");
    for (int step = 0; step < 6; ++step)
    {
      bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(10));
      bench.Act();
    }
    const std::vector<ChamberlainHint> before = bench.Shown();
    Assert::IsFalse(before.empty());
    Assert::IsTrue(bench.run.Restore(bench.run.SaveBytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(before == bench.Shown());
    Assert::IsFalse(bench.IsShown(HintKind::FirstBuild));
    bench.Clean();
  }

  // D118's first threat and old light: shown when the first unknown ships are heard of, and gone
  // once the seat answers.
  TEST_METHOD(TheFirstThreatBringsItsHintsUntilAnswered)
  {
    NewcomerBench bench(L"VectorZeroThreatHintTest");
    std::optional<std::size_t> threat;
    for (int step = 0; step < 6 * 24 * 3 && !threat.has_value(); ++step)
    {
      bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(10));
      for (const ChamberlainHint& hint : bench.Shown())
      {
        if (hint.kind == HintKind::Threat)
        {
          threat = hint.situation;
        }
      }
    }
    Assert::IsTrue(threat.has_value(), L"No threat hint in three days");
    Assert::IsTrue(bench.IsShown(HintKind::OldLight));
    const CommonLogic::SituationReading& reading = bench.run.View().Situations()[threat.value_or(0)];
    CommonLogic::OrderRequest answer;
    answer.kind = CommonLogic::OrderKind::Answer;
    answer.recipient = reading.report.region;
    answer.premise = reading.report.situation.about;
    answer.response = CommonLogic::Response::StandTo;
    Assert::IsTrue(bench.run.Submit(answer).has_value());
    bench.run.CatchUp(bench.run.Now() + SimDuration::Minutes(1));
    Assert::IsFalse(bench.IsShown(HintKind::Threat));
    Assert::IsFalse(bench.IsShown(HintKind::OldLight));
    bench.Clean();
  }
};

} // namespace GameLogicTests
