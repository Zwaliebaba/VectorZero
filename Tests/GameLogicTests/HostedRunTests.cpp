#include "pch.h"

#include "Catalogue.h"
#include "HostedRun.h"
#include "Ids.h"
#include "Order.h"
#include "SaveArchive.h"
#include "RulersDesk.h"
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
  // the two differ is refused (ADR-006 version 7).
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

  // A hosted run has a raiders' base, which the save does not hold yet (ADR-014): its own save is
  // refused, and the run in play goes on.
  TEST_METHOD(AHostedRunWithABaseCannotYetBeRestored)
  {
    HostedRun run;
    run.CatchUp(SimTime::Start() + SimDuration::Hours(1));
    Assert::IsFalse(run.Restore(run.SaveBytes(), run.DelayScaleHundredths()));
    Assert::AreEqual(SimDuration::Hours(1).InMilliseconds(), run.Now().InMilliseconds());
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
