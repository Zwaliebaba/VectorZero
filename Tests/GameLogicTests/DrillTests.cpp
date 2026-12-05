#include "pch.h"

#include "Arden.h"
#include "Briefing.h"
#include "Catalogue.h"
#include "Desk.h"
#include "Drill.h"
#include "HostedRun.h"
#include "Ids.h"
#include "Order.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "Situation.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::Drill;
using CommonLogic::DrillEvents;
using CommonLogic::DrillStep;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::HostedRun;

namespace GameLogicTests
{

namespace
{

/// The drill's run (ADR-023): the one-raid run, on its own.
[[nodiscard]] HostedRun DrillRun()
{
  HostedRun run;
  if (!run.Begin(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, GameLogic::HOSTED_RUN_SEED, HostedRun::Raids::Drill))
  {
    throw std::logic_error("The drill's run could not be built.");
  }
  return run;
}

[[nodiscard]] CommonLogic::DrillWorld WorldOf(HostedRun& _run)
{
  CommonLogic::DrillWorld world;
  world.catchUp = [&_run](SimTime _now) { _run.CatchUp(_now); };
  world.view = [&_run]() -> const CommonLogic::PlaceView& { return _run.View(); };
  return world;
}

[[nodiscard]] DrillEvents Next()
{
  DrillEvents events;
  events.next = true;
  return events;
}

/// The step _drill is on; the test fails when it has ended.
[[nodiscard]] DrillStep StepOf(const Drill& _drill)
{
  const std::optional<DrillStep> step = _drill.Step();
  if (!step.has_value())
  {
    throw std::logic_error("The drill has ended.");
  }
  return *step;
}

/// The player answers Home's raid as a drill's step 5 asks: the first open "unknown ships" situation.
[[nodiscard]] std::optional<std::uint64_t> AnswerTheRaid(HostedRun& _run, CommonLogic::PlaceId _home)
{
  for (const CommonLogic::SituationReading& reading : _run.View().Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (reading.report.region == _home && situation.about.kind == CommonLogic::SituationKind::UnknownContactInbound &&
        !situation.ended.has_value())
    {
      CommonLogic::OrderRequest answer;
      answer.kind = CommonLogic::OrderKind::Answer;
      answer.recipient = _home;
      answer.response = CommonLogic::Response::StandTo;
      answer.premise = situation.about;
      return _run.Submit(answer);
    }
  }
  return std::nullopt;
}

/// The value _value holds; the test fails when it holds none.
template <typename T> [[nodiscard]] const T& Held(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("Expected a value.");
  }
  return *_value;
}

/// The Briefing of _run's seat at _run's own time, read as the client reads it.
[[nodiscard]] CommonLogic::Briefing BriefingOf(const HostedRun& _run, const CommonLogic::StarSystem& _arden)
{
  std::vector<CommonLogic::DeskRegion> regions;
  for (const CommonLogic::BriefRegion& region : _run.Brief().regions)
  {
    regions.push_back({region.region, region.governor});
  }
  const std::vector<CommonLogic::InMotion> inMotion = CommonLogic::OperationsInMotion(_run.View());
  CommonLogic::DeskInputs inputs;
  inputs.now = _run.Now();
  inputs.seat = _run.SeatNow();
  inputs.delayScaleHundredths = _run.DelayScaleHundredths();
  inputs.regions = regions;
  inputs.inMotion = inMotion;
  return CommonLogic::ReadBriefing(_run.View(), _arden, inputs);
}

/// "Mon 07:18", as the drill's clock shows it.
[[nodiscard]] std::string Clock(SimTime _time)
{
  return CommonLogic::FormatClock(_time, SimDuration::Hours(7));
}

} // namespace

// MvpPlan S4.18 and Interface.md 11: the drill, played headless with scripted taps.
TEST_CLASS(DrillTests)
{
public:
  TEST_METHOD(TheNineStepsArePlayedAndEveryCheckPasses)
  {
    HostedRun run = DrillRun();
    const CommonLogic::PlaceId home = run.Brief().regions.front().region;
    const CommonLogic::DrillWorld world = WorldOf(run);
    Drill drill(home, run.Now());

    // 1 and 2: the Briefing and the top bar, each moved on by Next.
    Assert::IsTrue(StepOf(drill) == DrillStep::Briefing && drill.StepNumber() == 1);
    Assert::IsFalse(drill.Update({}, world), L"nothing moves on without the player");
    Assert::IsTrue(drill.Update(Next(), world));
    Assert::IsTrue(StepOf(drill) == DrillStep::AboardTheCourtShip);
    Assert::IsTrue(drill.Update(Next(), world));

    // 3: the clock ran until Home's raid was heard, a quarter of an hour after the start.
    Assert::IsTrue(StepOf(drill) == DrillStep::RaidCard);
    Assert::AreEqual(std::string("Mon 07:18"), Clock(drill.Now()));
    Assert::IsTrue(drill.Skipped() == SimDuration::Minutes(18));
    Assert::IsFalse(drill.Update(Next(), world), L"Next does not open the card");
    DrillEvents opened;
    opened.raidCardOpened = true;
    Assert::IsTrue(drill.Update(opened, world));

    // 4 and 5: the delay bar, then an answer sent.
    Assert::IsTrue(StepOf(drill) == DrillStep::DelayBar);
    Assert::IsTrue(drill.Update(Next(), world));
    Assert::IsTrue(StepOf(drill) == DrillStep::Answers);
    Assert::IsFalse(drill.Update(Next(), world), L"the answer must be sent");
    const std::optional<std::uint64_t> answer = AnswerTheRaid(run, home);
    Assert::IsTrue(answer.has_value());
    Assert::IsTrue(drill.Update({}, world));
    Assert::IsTrue(drill.Answer() == answer);

    // 6: the clock ran until the answer was confirmed.
    Assert::IsTrue(StepOf(drill) == DrillStep::OrderOnItsWay);
    const CommonLogic::OrderRecord* record = run.View().FindOrder(Held(answer));
    // Sent at 07:18, it lands at 07:35 and its confirmation is heard at 07:55: the clock stops within
    // a minute of it.
    Assert::IsTrue(record != nullptr && Held(record->acknowledged) <= drill.Now());
    Assert::IsTrue(drill.Now() - Held(record->acknowledged) < CommonLogic::DRILL_CLOCK_STEP);
    Assert::AreEqual(std::string("Mon 07:55"), Clock(drill.Now()));
    Assert::IsTrue(drill.Update(Next(), world));

    // 7: two days on, the siege of Tuve, answered by standing orders.
    Assert::IsTrue(StepOf(drill) == DrillStep::Siege);
    Assert::AreEqual(std::string("Wed 12:07"), Clock(drill.Now()));
    DrillEvents report;
    report.siegeReportOpened = true;
    Assert::IsTrue(drill.Update(report, world));

    // 8: a standing order of Home changed and sent.
    Assert::IsTrue(StepOf(drill) == DrillStep::StandingOrders);
    Assert::IsFalse(drill.Update(Next(), world));
    CommonLogic::OrderRequest change;
    change.kind = CommonLogic::OrderKind::SetStandingAnswer;
    change.recipient = home;
    change.response = CommonLogic::Response::Shadow;
    Assert::IsTrue(run.Submit(change).has_value());
    Assert::IsTrue(drill.Update({}, world));

    // 9: the raid is over, and Done for now ends the drill.
    Assert::IsTrue(StepOf(drill) == DrillStep::RaidOver && drill.StepNumber() == 9);
    Assert::AreEqual(std::string("Wed 15:39"), Clock(drill.Now()));
    DrillEvents done;
    done.visitEnded = true;
    Assert::IsTrue(drill.Update(done, world));
    Assert::IsTrue(drill.Ended() && !drill.Step().has_value());
    Assert::IsTrue(drill.PassedOver().empty());
  }

  // ADR-023: the drill's run is a run of its own; the real run is neither caught up nor changed.
  TEST_METHOD(TheRealRunIsByteForByteTheSameAfterTheDrill)
  {
    HostedRun real;
    real.CatchUp(SimTime::Start() + SimDuration::Minutes(3));
    const std::vector<std::byte> before = real.SaveBytes();
    const SimTime realNow = real.Now();

    HostedRun run = DrillRun();
    const CommonLogic::PlaceId home = run.Brief().regions.front().region;
    const CommonLogic::DrillWorld world = WorldOf(run);
    Drill drill(home, run.Now());
    for (int step = 0; step < 4; ++step)
    {
      DrillEvents events = Next();
      events.raidCardOpened = true;
      static_cast<void>(drill.Update(events, world));
    }
    static_cast<void>(AnswerTheRaid(run, home));
    static_cast<void>(drill.Update({}, world));
    static_cast<void>(drill.Update(Next(), world));
    Assert::IsTrue(drill.Now() > SimTime::Start() + SimDuration::Days(2), L"the drill ran days ahead");

    Assert::IsTrue(real.Now() == realNow);
    Assert::IsTrue(real.SaveBytes() == before);
  }

  // ADR-023: the two clocks are independent. The drill's jump does not move the real run, and the
  // real run's catch-up does not move the drill.
  TEST_METHOD(TheDrillsClockAndTheRealRunsClockAreIndependent)
  {
    HostedRun real;
    const SimTime realStart = SimTime::Start() + SimDuration::Minutes(3);
    real.CatchUp(realStart);

    HostedRun run = DrillRun();
    const CommonLogic::PlaceId home = run.Brief().regions.front().region;
    const CommonLogic::DrillWorld world = WorldOf(run);
    Drill drill(home, run.Now());
    Assert::IsTrue(drill.Update(Next(), world));
    Assert::IsTrue(drill.Update(Next(), world));
    Assert::IsTrue(drill.Skipped() > SimDuration(), L"the drill's clock jumped");
    Assert::IsTrue(real.Now() == realStart, L"and the real run's did not");

    const SimTime drillNow = drill.Now();
    const SimTime drillRunNow = run.Now();
    real.CatchUp(realStart + SimDuration::Hours(6));
    Assert::IsTrue(drill.Now() == drillNow && run.Now() == drillRunNow, L"the real run's catch-up does not move the drill");
  }

  // The owner's decision of 5 December 2026 (ADR-023): the drill's run has no convoys, so when the
  // drill stops on the raid card, the raid of Home is the first card of the Briefing.
  TEST_METHOD(TheRaidCardLeadsTheBriefingWhenTheDrillStopsOnIt)
  {
    HostedRun run = DrillRun();
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::PlaceId home = run.Brief().regions.front().region;
    Assert::IsTrue(BriefingOf(run, arden).cards.empty(), L"at the drill's start, nothing has reached the seat");

    const CommonLogic::DrillWorld world = WorldOf(run);
    Drill drill(home, run.Now());
    Assert::IsTrue(drill.Update(Next(), world) && drill.Update(Next(), world));
    Assert::IsTrue(StepOf(drill) == DrillStep::RaidCard);
    const CommonLogic::Briefing briefing = BriefingOf(run, arden);
    Assert::IsFalse(briefing.cards.empty());
    const CommonLogic::BriefingCard& first = briefing.cards.front();
    Assert::IsTrue(first.kind == CommonLogic::CardKind::Raid && first.region == home);
    Assert::IsTrue(first.group == CommonLogic::BriefingGroup::NeedsYou || first.group == CommonLogic::BriefingGroup::YoursToChange);
  }

  // A step whose event does not come in time is passed over, and the drill goes on (Interface.md 11.2).
  TEST_METHOD(AStepWhoseEventDoesNotComeIsPassedOver)
  {
    HostedRun run = DrillRun();
    // The Pale has no raid in the one-raid run: nothing is heard there within the day step 3 waits.
    const CommonLogic::PlaceId pale = run.Brief().regions.back().region;
    const CommonLogic::DrillWorld world = WorldOf(run);
    Drill drill(pale, run.Now());
    Assert::IsTrue(drill.Update(Next(), world));
    Assert::IsTrue(drill.Update(Next(), world));
    Assert::IsTrue(StepOf(drill) == DrillStep::DelayBar);
    Assert::AreEqual(std::size_t{1}, drill.PassedOver().size());
    Assert::IsTrue(drill.PassedOver().front() == DrillStep::RaidCard);
  }
};

} // namespace GameLogicTests
