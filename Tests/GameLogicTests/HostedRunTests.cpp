#include "pch.h"

#include "Catalogue.h"
#include "FirstWeek.h"
#include "HostedRun.h"
#include "Ids.h"
#include "Order.h"
#include "SaveArchive.h"
#include "RulersDesk.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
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

[[nodiscard]] std::size_t CountOf(const std::string& _text, const std::string& _part)
{
  std::size_t count = 0;
  for (std::size_t at = _text.find(_part); at != std::string::npos; at = _text.find(_part, at + _part.size()))
  {
    ++count;
  }
  return count;
}

} // namespace

// ADR-016: the run the one-process server holds for the client.
TEST_CLASS(HostedRunTests)
{
public:
  TEST_METHOD(TheFirstRunIsTheRulersDeskWithItsBrief)
  {
    const HostedRun run;
    Assert::AreEqual(std::int64_t{0}, run.Now().InMilliseconds());
    Assert::AreEqual(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, run.DelayScaleHundredths());

    const CommonLogic::SeatBrief& brief = run.Brief();
    Assert::AreEqual(std::size_t{3}, brief.regions.size());
    Assert::AreEqual(std::string("Home"), brief.regions[0].name);
    Assert::AreEqual(std::string("the Pale"), brief.regions[2].name);
    Assert::AreEqual(std::size_t{3}, brief.regions[0].settlements.size()); // Halla, Brask and Tuve
    Assert::AreEqual(std::size_t{2}, brief.regions[2].settlements.size()); // Pale Harbor and Farpoint
    Assert::AreEqual(std::size_t{2}, brief.regions[1].pools.size());
    Assert::AreEqual(std::size_t{6}, brief.forces.size());
    Assert::IsTrue(brief.regions[2].doctrine.AnswerTo(CommonLogic::SituationKind::UnknownContactInbound) ==
                   CommonLogic::DefaultResponse(CommonLogic::SituationKind::UnknownContactInbound));

    // The seat is aboard the court ship, a day short of Vesper Works (section 12).
    const CommonLogic::SeatLocation seat = run.SeatNow();
    Assert::IsTrue(seat.flight.has_value());
    const std::optional<CommonLogic::ForceId> aboard = brief.aboard;
    Assert::IsTrue(aboard.has_value());
    const auto court = std::ranges::find_if(brief.forces, [&](const CommonLogic::BriefForce& _force)
                                            { return aboard.has_value() && _force.force == *aboard; });
    Assert::IsTrue(court != brief.forces.end());
    Assert::AreEqual(std::string("the court ship"), court->name);
  }

  // HostedRun::Restore names a loaded universe with a freshly built desk's ids (ADR-016, reading 10):
  // section 12's desk hands them out in this order, whatever the seed, stream or delay scale.
  TEST_METHOD(TheDeskHandsOutItsIdsInAFixedOrder)
  {
    for (const std::int32_t scale : {100, 500, 0})
    {
      const GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(GameLogic::HOSTED_RUN_SEED + 1, GameLogic::HOSTED_RUN_STREAM + 1, scale);
      Assert::IsTrue(desk.homeMaterials == 0 && desk.homePropellant == 1 && desk.vesperMaterials == 2 && desk.vesperPropellant == 3 &&
                     desk.paleMaterials == 4 && desk.palePropellant == 5);
      Assert::IsTrue(desk.homeSquadron.index == 0 && desk.escort.index == 1 && desk.courtShip.index == 2 && desk.vesperGuard.index == 3 &&
                     desk.paleGuard.index == 4 && desk.relief.index == 5);
      Assert::IsTrue(desk.home.index == 0 && desk.vesper.index == 1 && desk.pale.index == 2);
      Assert::IsTrue(desk.halla.index == 0 && desk.brask.index == 1 && desk.tuve.index == 2 && desk.vesperWorks.index == 3 &&
                     desk.vesperCut.index == 4 && desk.paleHarbor.index == 5 && desk.farpoint.index == 6);
      Assert::IsTrue(desk.homeSquadronCommand.index == 3 && desk.escortCommand.index == 4 && desk.courtShipCommand.index == 5 &&
                     desk.vesperGuardCommand.index == 6 && desk.paleGuardCommand.index == 7 && desk.reliefCommand.index == 8);
      Assert::IsTrue(desk.homeArray.index == 0 && desk.vesperWorksSensor.index == 1 && desk.paleHarborSensor.index == 2 &&
                     desk.farpointSensor.index == 3);
      Assert::IsTrue(desk.seat.index == 0);
    }
  }

  TEST_METHOD(TheFirstWeekHandsOutItsIdsInAFixedOrder)
  {
    // ADR-035: a restored first week is named by a fresh one, as the desk is.
    const GameLogic::FirstWeek first = GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM);
    for (const std::int32_t scale : {100, 500, 0})
    {
      const GameLogic::FirstWeek week = GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM, scale);
      Assert::IsTrue(week.seat == first.seat && week.commandSensor == first.commandSensor && week.cradle == first.cradle);
      Assert::IsTrue(week.start.region == first.start.region && week.start.materials == first.start.materials &&
                     week.start.propellant == first.start.propellant && week.start.settlement == first.start.settlement &&
                     week.start.outpost == first.start.outpost);
    }
  }

  TEST_METHOD(AFirstWeekRunIsHostedWithItsOutpostAndItsBrief)
  {
    HostedRun run(HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Hosting() == HostedRun::Scenario::FirstWeek);
    const GameLogic::FirstWeek week = GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM);
    const CommonLogic::SeatBrief& brief = run.Brief();
    Assert::IsTrue(brief.system == CommonLogic::SystemKind::Valen); // stage B's Valen, told as A's (ADR-063)
    Assert::AreEqual(std::size_t{1}, brief.regions.size());
    Assert::IsTrue(brief.regions.front().region == week.start.region && brief.regions.front().governor == week.cradle);
    Assert::AreEqual(std::size_t{2}, brief.regions.front().pools.size());
    Assert::IsTrue(brief.forces.empty() && !brief.aboard.has_value());
    // The seat is on Cradle, and hears of its outpost a moment after the start (ADR-034).
    Assert::IsTrue(run.SeatNow().body == week.cradle && !run.SeatNow().flight.has_value());
    run.CatchUp(SimTime::Start() + SimDuration::Seconds(1));
    Assert::AreEqual(std::size_t{1}, run.View().Outposts().size());
    Assert::IsTrue(run.View().Outposts().front().report.body == week.cradle);

    // The Ruler's Desk names its own system, and a new first week replaces it.
    HostedRun desk;
    Assert::IsTrue(desk.Hosting() == HostedRun::Scenario::RulersDesk && desk.Brief().system == CommonLogic::SystemKind::Arden);
    Assert::IsTrue(desk.BeginFirstWeek(500));
    Assert::IsTrue(desk.Hosting() == HostedRun::Scenario::FirstWeek && desk.DelayScaleHundredths() == 500);
    Assert::IsFalse(desk.BeginFirstWeek(-1));
    Assert::IsTrue(desk.Begin(100, 7, HostedRun::Raids::OneRaid));
    Assert::IsTrue(desk.Hosting() == HostedRun::Scenario::RulersDesk);
  }

  TEST_METHOD(TheSeatBuildsAtCradleThroughTheRun)
  {
    HostedRun run(HostedRun::Scenario::FirstWeek);
    const GameLogic::FirstWeek week = GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM);
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Build;
    request.recipient = week.start.region;
    request.outpost = week.start.outpost;
    request.module = CommonLogic::ModuleKind::Defenses;
    Assert::IsTrue(run.Submit(request).has_value());
    // The seat is at Cradle, so the order lands at once and the next report holds the build.
    run.CatchUp(SimTime::Start() + SimDuration::Minutes(1));
    const CommonLogic::OutpostReport& report = run.View().Outposts().front().report;
    Assert::AreEqual(std::size_t{1}, report.queue.size());
    Assert::IsTrue(report.queue.front().kind == CommonLogic::ModuleKind::Defenses && report.queue.front().level == 1);
  }

  TEST_METHOD(ASaveIsRestoredOnlyIntoARunOfItsOwnScenario)
  {
    HostedRun week(HostedRun::Scenario::FirstWeek);
    week.CatchUp(SimTime::Start() + SimDuration::Hours(3));
    const std::vector<std::byte> weekBytes = week.SaveBytes();
    HostedRun desk;
    const std::vector<std::byte> deskBytes = desk.SaveBytes();
    Assert::IsTrue(GameLogic::SavedSystem(weekBytes) == CommonLogic::SystemKind::ValenWithSplint);
    Assert::IsTrue(GameLogic::SavedSystem(deskBytes) == CommonLogic::SystemKind::Arden);
    Assert::IsFalse(GameLogic::SavedSystem({}).has_value());

    // ADR-035: a save of one scenario never becomes a run of the other, and the run goes on.
    Assert::IsFalse(desk.Restore(weekBytes, week.DelayScaleHundredths()));
    Assert::IsTrue(desk.Hosting() == HostedRun::Scenario::RulersDesk);
    HostedRun other(HostedRun::Scenario::FirstWeek);
    Assert::IsFalse(other.Restore(deskBytes, desk.DelayScaleHundredths()));
    Assert::IsTrue(other.Hosting() == HostedRun::Scenario::FirstWeek && other.Now() == SimTime::Start());

    // Its own is restored to the same state.
    Assert::IsTrue(other.Restore(weekBytes, week.DelayScaleHundredths()));
    Assert::IsTrue(other.Now() == week.Now());
    Assert::IsTrue(other.SaveBytes() == weekBytes);
    Assert::IsTrue(other.Brief().system == CommonLogic::SystemKind::Valen);
    Assert::AreEqual(std::size_t{1}, other.View().Outposts().size());
  }

  // D248, ADR-063: a new run is in stage B's Valen from its start, Splint and all, but the seat is told
  // of stage A's until stage B starts, so that Splint is on no map in A's week; a run restored in B is
  // told of B's.
  TEST_METHOD(SplintIsToldOnlyFromStageB)
  {
    HostedRun run(HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(GameLogic::SavedSystem(run.SaveBytes()) == CommonLogic::SystemKind::ValenWithSplint);
    Assert::IsTrue(run.Brief().system == CommonLogic::SystemKind::Valen);
    run.CatchUp(GameLogic::StageBStart() - SimDuration::Minutes(1));
    Assert::IsTrue(run.Brief().system == CommonLogic::SystemKind::Valen);
    run.CatchUp(GameLogic::StageBStart());
    Assert::IsTrue(run.Brief().system == CommonLogic::SystemKind::ValenWithSplint);

    HostedRun restored(HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(restored.Brief().system == CommonLogic::SystemKind::Valen);
    Assert::IsTrue(restored.Restore(run.SaveBytes(), run.DelayScaleHundredths()));
    Assert::IsTrue(restored.Brief().system == CommonLogic::SystemKind::ValenWithSplint);
    Assert::IsTrue(GameLogic::StageBStart() == GameLogic::FirstWeekTime(8, 19));
  }

  TEST_METHOD(ItCatchesUpAndNeverGoesBack)
  {
    HostedRun run;
    run.CatchUp(SimTime::Start() + SimDuration::Hours(6));
    Assert::AreEqual(SimDuration::Hours(6).InMilliseconds(), run.Now().InMilliseconds());
    run.CatchUp(SimTime::Start() + SimDuration::Hours(1));
    Assert::AreEqual(SimDuration::Hours(6).InMilliseconds(), run.Now().InMilliseconds());
  }

  TEST_METHOD(TheSeatSendsADoctrineChange)
  {
    HostedRun run;
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SetStandingAnswer;
    request.recipient = run.Brief().regions[2].region;
    request.response = CommonLogic::Response::Shadow;
    const std::optional<CommonLogic::OrderMoments> drafted = run.Draft(request);
    Assert::IsTrue(drafted.has_value());
    const std::optional<std::uint64_t> sent = run.Submit(request);
    Assert::IsTrue(sent.has_value());
    Assert::AreEqual(std::size_t{1}, run.View().Orders().size());
    Assert::IsTrue(run.View().Orders()[0].drafted.lands > run.Now());
  }

  TEST_METHOD(ANewRunStartsAgainAtItsScale)
  {
    HostedRun run;
    run.CatchUp(SimTime::Start() + SimDuration::Days(1));
    Assert::IsTrue(run.Begin(500, 7, HostedRun::Raids::OneRaid));
    Assert::AreEqual(std::int64_t{0}, run.Now().InMilliseconds());
    Assert::AreEqual(500, run.DelayScaleHundredths());
    Assert::IsTrue(run.Begin(0, 7, HostedRun::Raids::Fortnight));
    Assert::AreEqual(0, run.DelayScaleHundredths());
    Assert::IsFalse(run.Begin(-1, 7, HostedRun::Raids::Fortnight));
    Assert::AreEqual(0, run.DelayScaleHundredths());
  }

  // Run.sav holds the delay scale twice, in the universe and in the client's marks: a file where
  // the two differ is refused (ADR-006, run-file frame 1).
  TEST_METHOD(AUniverseWhoseScaleDiffersFromTheMarksIsRefused)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM, 500);
    static_cast<void>(desk.universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(3)));
    const std::vector<std::byte> bytes = desk.universe.Save().Bytes();
    Assert::IsFalse(GameLogic::LoadUniverse(bytes, 100).has_value());
    Assert::IsTrue(GameLogic::LoadUniverse(bytes, 500).has_value());

    // Restored, the run is the saved one, with its brief.
    HostedRun run;
    Assert::IsFalse(run.Restore(bytes, 100));
    Assert::AreEqual(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, run.DelayScaleHundredths());
    Assert::IsTrue(run.Restore(bytes, 500));
    Assert::AreEqual(500, run.DelayScaleHundredths());
    Assert::AreEqual(SimDuration::Hours(3).InMilliseconds(), run.Now().InMilliseconds());
    Assert::AreEqual(std::size_t{3}, run.Brief().regions.size());
  }

  // A hosted run has a raiders' base, a group of its own that the save now carries (ADR-006, universe
  // format 7): saved, restored and caught up, it is the same state as a run that never stopped.
  TEST_METHOD(AHostedRunWithABaseIsRestoredToTheSameState)
  {
    HostedRun stopped;
    stopped.CatchUp(SimTime::Start() + SimDuration::Hours(30));
    HostedRun restored;
    Assert::IsTrue(restored.Restore(stopped.SaveBytes(), stopped.DelayScaleHundredths()));
    Assert::AreEqual(SimDuration::Hours(30).InMilliseconds(), restored.Now().InMilliseconds());
    Assert::AreEqual(std::size_t{3}, restored.Brief().regions.size());

    HostedRun straight;
    straight.CatchUp(SimTime::Start() + SimDuration::Days(3));
    restored.CatchUp(SimTime::Start() + SimDuration::Days(3));
    Assert::IsTrue(straight.SaveBytes() == restored.SaveBytes());

    // A save cut short is refused, and the run in play goes on.
    std::vector<std::byte> cut = stopped.SaveBytes();
    cut.resize(cut.size() / 2);
    Assert::IsFalse(restored.Restore(std::move(cut), stopped.DelayScaleHundredths()));
    Assert::AreEqual(SimDuration::Days(3).InMilliseconds(), restored.Now().InMilliseconds());
  }

  // The catch-up a resumed launch makes before its first frame (ADR-081): a first week saved at its start and three days in,
  // restored and caught up over an hour, a day and a week, each timed for the log.
  TEST_METHOD(AResumedFirstWeeksCatchUpIsTimedOverAnHourADayAndAWeek)
  {
    for (const std::int64_t savedAtHours : {std::int64_t{0}, std::int64_t{72}})
    {
      HostedRun saved(HostedRun::Scenario::FirstWeek);
      saved.CatchUp(SimTime::Start() + SimDuration::Hours(savedAtHours));
      const std::vector<std::byte> bytes = saved.SaveBytes();
      for (const std::int64_t spanHours : {std::int64_t{1}, std::int64_t{24}, std::int64_t{168}})
      {
        HostedRun resumed(HostedRun::Scenario::FirstWeek);
        const auto started = std::chrono::steady_clock::now();
        Assert::IsTrue(resumed.Restore(bytes, saved.DelayScaleHundredths()));
        const auto restored = std::chrono::steady_clock::now();
        const SimTime target = resumed.Now() + SimDuration::Hours(spanHours);
        const std::uint64_t firedBefore = resumed.EventsFired();
        resumed.CatchUp(target);
        const auto caughtUp = std::chrono::steady_clock::now();
        Assert::AreEqual(target.InMilliseconds(), resumed.Now().InMilliseconds());
        Logger::WriteMessage(std::format("CatchUp: saved at {} h, {} h caught up: restore {:.1f} ms, catch-up {:.1f} ms, {} events\n",
                                         savedAtHours, spanHours, std::chrono::duration<double, std::milli>(restored - started).count(),
                                         std::chrono::duration<double, std::milli>(caughtUp - restored).count(),
                                         resumed.EventsFired() - firedBefore)
                               .c_str());
      }
    }
  }

  // ADR-081 on ADR-005: a resumed launch catches up on its own thread to the clock's now at launch, and its loop's first
  // catch-up covers the seconds after. The two steps give the state one would, byte for byte in the save.
  TEST_METHOD(AResumedFirstWeekCaughtUpInTwoStepsIsInTheStateOfOne)
  {
    HostedRun saved(HostedRun::Scenario::FirstWeek);
    saved.CatchUp(SimTime::Start() + SimDuration::Hours(72));
    const std::vector<std::byte> bytes = saved.SaveBytes();
    HostedRun oneStep(HostedRun::Scenario::FirstWeek);
    HostedRun twoSteps(HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(oneStep.Restore(bytes, saved.DelayScaleHundredths()) && twoSteps.Restore(bytes, saved.DelayScaleHundredths()));
    const SimTime now = oneStep.Now() + SimDuration::Days(7);
    oneStep.CatchUp(now);
    twoSteps.CatchUp(now - SimDuration::Seconds(3));
    twoSteps.CatchUp(now);
    Assert::IsTrue(oneStep.SaveBytes() == twoSteps.SaveBytes());
  }

  // The reveal of the truth (ADR-015): appended to Truth.log in the run folder, a block a reveal.
  TEST_METHOD(TheTruthIsWrittenBesideTheLogs)
  {
    HostedRun run;
    run.CatchUp(SimTime::Start() + SimDuration::Hours(2));
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroTruthTest";
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    Assert::IsTrue(std::filesystem::create_directories(folder, error));
    Assert::IsTrue(run.RevealTruth(folder));
    Assert::IsTrue(run.RevealTruth(folder));

    std::ifstream file(folder / std::string(GameLogic::TRUTH_FILE_NAME), std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    Assert::IsTrue(text.starts_with("# Truth at +0d 02:00:00.000 Mon 09:00, delay scale 100\r\n"));
    Assert::AreEqual(std::size_t{2}, CountOf(text, "# Truth at"));
    Assert::IsTrue(CountOf(text, "\tdocked at Halla") > 0);
    Assert::IsTrue(CountOf(text, "\traiders\t") > 0);
    Assert::IsTrue(CountOf(text, "settlement\tFarpoint\t") == 2);
    Assert::IsTrue(CountOf(text, "store\t#0\tmaterials\t") == 2);
    std::filesystem::remove_all(folder, error);

    // A folder that does not exist cannot be written to.
    Assert::IsFalse(run.RevealTruth(folder / L"missing"));
  }
};

} // namespace GameLogicTests
