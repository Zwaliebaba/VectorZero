#include "pch.h"

#include "ChamberlainHint.h"
#include "GovernorRequest.h"
#include "HostedRun.h"
#include "Message.h"
#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Pool.h"
#include "RequestDraft.h"
#include "ResearchReport.h"
#include "RunLog.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Valen.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <map>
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

  /// The map the seat's brief names, made again when it changes, as the client's is (ADR-035): stage B
  /// tells Splint from day 8 (D248).
  void FollowTheBrief()
  {
    if (run.Brief().system != systemKind)
    {
      systemKind = run.Brief().system;
      system = CommonLogic::MakeSystem(systemKind);
    }
  }

  /// Answers each request the seat has heard and not answered, as its card on the rail offers (ADR-062):
  /// Send where the request drafts an order, Grant for leave to found, Refuse where nothing is drafted.
  void AnswerRequests()
  {
    const std::vector<CommonLogic::RequestReading> readings(run.View().Requests().begin(), run.View().Requests().end());
    for (const CommonLogic::RequestReading& reading : readings)
    {
      const std::uint32_t asked = reading.report.request;
      const bool answered =
        std::ranges::any_of(run.View().Orders(), [asked](const CommonLogic::OrderRecord& _record)
                            { return _record.order.kind == CommonLogic::OrderKind::AnswerRequest && _record.order.request == asked; });
      if (answered)
      {
        continue;
      }
      if (reading.report.about.kind == CommonLogic::RequestKind::Found)
      {
        const std::optional<CommonLogic::OrderRequest> grant =
          CommonLogic::AnswerOrderFor(reading.report, CommonLogic::RequestAnswer::Granted);
        Assert::IsTrue(grant.has_value() && run.Submit(*grant).has_value(), L"Leave to found was not granted");
        continue;
      }
      const std::optional<CommonLogic::OrderRequest> drafted = CommonLogic::DraftedOrderFor(reading.report, run.View(), system, run.Now());
      const std::optional<CommonLogic::OrderRequest> answer = CommonLogic::AnswerOrderFor(
        reading.report, drafted.has_value() ? CommonLogic::RequestAnswer::Sent : CommonLogic::RequestAnswer::Refused);
      Assert::IsTrue(answer.has_value());
      if (drafted.has_value())
      {
        Assert::IsTrue(run.Submit(*drafted).has_value(), L"A request's drafted order was refused");
      }
      Assert::IsTrue(run.Submit(answer.value_or(CommonLogic::OrderRequest{})).has_value(), L"A request's answer was refused");
    }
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
      if (hint.waiting)
      {
        continue; // nothing to do but wait
      }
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
        request.errand = hint.errand; // a founding's governor keeps the order's Steady temperament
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
      case HintPoint::Request:
      case HintPoint::Outpost:
        // Nothing to send: it waits, or looks, or decides on a sheet the bench does not open.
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
  CommonLogic::SystemKind systemKind = CommonLogic::SystemKind::Valen;
  GameLogic::HostedRun run;
  CommonLogic::PlaceId region;
  std::vector<HintKind> seen;
};

/// A seat's view in stage B, built by hand (SB.11): Cradle at home with its Lab and Shipyard standing
/// at their highest and the settler researched, a week and a day into the run. What a test adds to it
/// is heard or recorded as the run would.
class StageBBench
{
public:
  static constexpr CommonLogic::PlaceId HOME{1};
  static constexpr CommonLogic::PlaceId COLONY{3};

  StageBBench()
    : system(CommonLogic::MakeValen()),
      cradle(system.FindBody("Cradle").value_or(CommonLogic::BodyId{})),
      marrow(system.FindBody("Marrow").value_or(CommonLogic::BodyId{})),
      now(SimTime::Start() + SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS + 1))
  {
    home.outpost = 0;
    home.body = cradle;
    home.region = HOME;
    home.state.atHome = true;
    for (const auto& [module, site] :
         {std::pair{ModuleKind::Command, 0}, std::pair{ModuleKind::Shipyard, 1}, std::pair{ModuleKind::Lab, 2}})
    {
      const auto index = static_cast<std::size_t>(module);
      home.state.levels[index] = CommonLogic::HighestLevel(module);
      home.state.queuedLevels[index] = home.state.levels[index];
      home.state.sites[index] = site;
    }
    home.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::SettlerShip)] = true;
    home.stores = {Store(CommonLogic::Resource::Materials, 1000), Store(CommonLogic::Resource::Propellant, 1000)};
  }

  [[nodiscard]] static CommonLogic::StoreReport Store(CommonLogic::Resource _resource, std::int64_t _units)
  {
    CommonLogic::StoreReport store;
    store.resource = _resource;
    store.amountTenths = _units * CommonLogic::TENTHS_PER_UNIT;
    store.limitTenths = store.amountTenths * 2;
    return store;
  }

  template <class Payload> void Hear(const Payload& _payload)
  {
    CommonLogic::Message message;
    message.payload = _payload;
    view.Receive(message, now);
  }
  void HearHome()
  {
    home.asOf = now;
    Hear(home);
  }
  void HearColony()
  {
    CommonLogic::OutpostReport colony;
    colony.outpost = 1;
    colony.body = marrow;
    colony.region = COLONY;
    colony.asOf = now;
    Hear(colony);
  }
  void HearRequest(std::uint32_t _index)
  {
    CommonLogic::RequestReport request;
    request.request = _index;
    request.about.kind = CommonLogic::RequestKind::Goods;
    request.about.region = COLONY;
    request.body = marrow;
    Hear(request);
  }

  /// _order, recorded as sent now, landing at once: at home it crosses no light.
  void Record(CommonLogic::Order _order)
  {
    _order.id = ++m_orders;
    _order.sent = now;
    CommonLogic::OrderMoments moments;
    moments.lands = now;
    view.Record(_order, moments);
  }

  [[nodiscard]] std::vector<ChamberlainHint> Pending() const
  {
    return CommonLogic::PendingHintsAt(view, system, now);
  }
  [[nodiscard]] std::optional<ChamberlainHint> Find(HintKind _kind) const
  {
    for (const ChamberlainHint& hint : Pending())
    {
      if (hint.kind == _kind)
      {
        return hint;
      }
    }
    return std::nullopt;
  }
  /// The hint of _kind, failing the test when none is pending.
  [[nodiscard]] ChamberlainHint Expect(HintKind _kind) const
  {
    const std::optional<ChamberlainHint> hint = Find(_kind);
    Assert::IsTrue(hint.has_value(), L"The hint is not pending.");
    return hint.value_or(ChamberlainHint{});
  }

  CommonLogic::StarSystem system;
  CommonLogic::BodyId cradle;
  CommonLogic::BodyId marrow;
  SimTime now;
  CommonLogic::OutpostReport home;
  CommonLogic::PlaceView view;

private:
  std::uint64_t m_orders = 0;
};

} // namespace

// SB.11, ADR-070: the chamberlain's hints for stage B's firsts, read from a view built by hand. Each
// is shown from its trigger until its done condition, and never comes back once done (ADR-042).
TEST_CLASS(StageBHintTests)
{
public:
  TEST_METHOD(TheCharterWaitsAWeekAndWalksReachInOrder)
  {
    StageBBench bench;
    bench.now = SimTime::Start() + SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS) - SimDuration::Minutes(1);
    bench.HearHome();
    Assert::IsFalse(bench.Find(HintKind::Charter).has_value(), L"Not in stage A's week");
    bench.now += SimDuration::Minutes(1);
    ChamberlainHint charter = bench.Expect(HintKind::Charter);
    Assert::IsTrue(charter.point == HintPoint::Research && !charter.waiting);
    Assert::IsTrue(charter.research == CommonLogic::ResearchItem::Freighter, L"Reach's second item first: the settler is researched");

    // Queued, the charter is next; while it is researched, a wait.
    CommonLogic::Order freighter;
    freighter.kind = CommonLogic::OrderKind::StartResearch;
    freighter.recipient = StageBBench::HOME;
    freighter.research = CommonLogic::ResearchItem::Freighter;
    bench.Record(freighter);
    CommonLogic::ResearchReport research;
    research.researched = bench.home.state.researched;
    research.queue = {{.item = CommonLogic::ResearchItem::Freighter}};
    bench.Hear(research);
    charter = bench.Expect(HintKind::Charter);
    Assert::IsTrue(charter.point == HintPoint::Research && !charter.waiting);
    Assert::IsTrue(charter.research == CommonLogic::ResearchItem::GovernorsCharter);
    CommonLogic::Order start = freighter;
    start.research = CommonLogic::ResearchItem::GovernorsCharter;
    bench.Record(start);
    charter = bench.Expect(HintKind::Charter);
    Assert::IsTrue(charter.research == CommonLogic::ResearchItem::GovernorsCharter && charter.waiting);
  }

  TEST_METHOD(TheCharterAsksForTheLabItsResearchNeeds)
  {
    // The client's own rules of the queue: below the level that opens the charter's tier, the Lab.
    StageBBench bench;
    const auto lab = static_cast<std::size_t>(ModuleKind::Lab);
    bench.home.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::Freighter)] = true;
    bench.home.state.levels[lab] = 1;
    bench.home.state.queuedLevels[lab] = 1;
    bench.HearHome();
    ChamberlainHint charter = bench.Expect(HintKind::Charter);
    Assert::IsTrue(charter.point == HintPoint::Module && charter.module == ModuleKind::Lab && !charter.waiting);
    Assert::AreEqual(2, charter.site);
    bench.home.state.queuedLevels[lab] = 2;
    bench.HearHome();
    charter = bench.Expect(HintKind::Charter);
    Assert::IsTrue(charter.point == HintPoint::Module && charter.waiting, L"Its level queued: a wait");
  }

  TEST_METHOD(TheCharterSendsASettlerToFoundInAnotherGroup)
  {
    StageBBench bench;
    for (const CommonLogic::ResearchItem item : CommonLogic::REACH_RESEARCH)
    {
      bench.home.state.researched[static_cast<std::size_t>(item)] = true;
    }
    bench.HearHome();
    std::optional<ChamberlainHint> charter = bench.Find(HintKind::Charter);
    Assert::IsTrue(charter.has_value() && charter->point == HintPoint::Ship && charter->shipKind == CommonLogic::ShipKind::Settler);
    bench.home.ships = {{.kind = CommonLogic::ShipKind::Settler}};
    bench.HearHome();
    charter = bench.Find(HintKind::Charter);
    Assert::IsTrue(charter.has_value() && charter->point == HintPoint::ShipQueue);

    bench.home.ships.clear();
    bench.home.fleet = {
      {.ship = 4, .kind = CommonLogic::ShipKind::Settler, .status = CommonLogic::ShipStatus::Docked, .body = bench.cradle}};
    bench.HearHome();
    charter = bench.Find(HintKind::Charter);
    if (!charter.has_value())
    {
      Assert::Fail(L"No charter hint for a docked settler.");
      return;
    }
    Assert::IsTrue(charter->point == HintPoint::Send && charter->errand == CommonLogic::ShipErrand::Found && charter->ship == 4u);
    Assert::IsFalse(bench.system.SameGroup(bench.cradle, charter->to), L"In another group");
    Assert::IsFalse(charter->waiting);
    Assert::AreEqual(CommonLogic::COLONY_CARGO_MATERIALS * CommonLogic::TENTHS_PER_UNIT, charter->materialsTenths);
    Assert::IsTrue(charter->propellantTenths > CommonLogic::COLONY_CARGO_PROPELLANT * CommonLogic::TENTHS_PER_UNIT, L"And the flight's");

    // Short of goods at home: a wait, not a send the run would refuse.
    bench.home.stores = {StageBBench::Store(CommonLogic::Resource::Materials, 1000),
                         StageBBench::Store(CommonLogic::Resource::Propellant, 1)};
    bench.HearHome();
    const ChamberlainHint waits = bench.Expect(HintKind::Charter);
    Assert::IsTrue(waits.point == HintPoint::Send && waits.waiting);

    // Sent, it is done, and stays done.
    CommonLogic::Order found;
    found.kind = CommonLogic::OrderKind::SendShip;
    found.recipient = StageBBench::HOME;
    found.ship = 4;
    found.site = waits.to;
    found.errand = CommonLogic::ShipErrand::Found;
    bench.Record(found);
    Assert::IsFalse(bench.Find(HintKind::Charter).has_value());
    bench.now += SimDuration::Days(3);
    Assert::IsFalse(bench.Find(HintKind::Charter).has_value());
  }

  TEST_METHOD(AFarBaseHeardEndsTheCharter)
  {
    StageBBench bench;
    bench.HearHome();
    Assert::IsTrue(bench.Find(HintKind::Charter).has_value());
    bench.HearColony();
    Assert::IsFalse(bench.Find(HintKind::Charter).has_value());
  }

  TEST_METHOD(TheFirstFarReportLeavesOnceThePlanIsSetOrTwoSummariesOn)
  {
    for (const bool setPlan : {true, false})
    {
      StageBBench bench;
      bench.HearHome();
      CommonLogic::Order found;
      found.kind = CommonLogic::OrderKind::SendShip;
      found.recipient = StageBBench::HOME;
      found.site = bench.marrow;
      found.errand = CommonLogic::ShipErrand::Found;
      bench.Record(found);
      Assert::IsFalse(bench.Find(HintKind::FirstFarReport).has_value(), L"Not before its report is heard");
      bench.now += SimDuration::Days(3);
      bench.HearColony();
      std::optional<ChamberlainHint> report = bench.Find(HintKind::FirstFarReport);
      Assert::IsTrue(report.has_value() && report->point == HintPoint::Outpost && report->to == bench.marrow &&
                     report->region == StageBBench::COLONY);
      if (setPlan)
      {
        CommonLogic::Order plan;
        plan.kind = CommonLogic::OrderKind::SetPlan;
        plan.recipient = StageBBench::COLONY;
        bench.Record(plan);
      }
      else
      {
        bench.now += SimDuration::Days(30);
      }
      Assert::IsFalse(bench.Find(HintKind::FirstFarReport).has_value());
      bench.HearColony();
      Assert::IsFalse(bench.Find(HintKind::FirstFarReport).has_value(), L"A later report does not bring it back");
    }
  }

  TEST_METHOD(TheFirstRequestLeavesOnceAnsweredOrOvertaken)
  {
    for (const bool answer : {true, false})
    {
      StageBBench bench;
      bench.HearHome();
      bench.HearColony();
      bench.HearRequest(5);
      std::optional<ChamberlainHint> request = bench.Find(HintKind::FirstRequest);
      Assert::IsTrue(request.has_value() && request->point == HintPoint::Request && request->request == 5u && request->to == bench.marrow);
      bench.now += SimDuration::Hours(1);
      if (answer)
      {
        CommonLogic::Order answered;
        answered.kind = CommonLogic::OrderKind::AnswerRequest;
        answered.recipient = StageBBench::COLONY;
        answered.request = 5;
        answered.answer = CommonLogic::RequestAnswer::Refused;
        bench.Record(answered);
      }
      else
      {
        bench.HearRequest(6);
      }
      Assert::IsFalse(bench.Find(HintKind::FirstRequest).has_value());
      bench.now += SimDuration::Hours(1);
      bench.HearRequest(7);
      Assert::IsFalse(bench.Find(HintKind::FirstRequest).has_value(), L"A later request does not bring it back");
    }
  }

  TEST_METHOD(AFirstRequestInStageAsWeekWaitsForB)
  {
    StageBBench bench;
    bench.now = SimTime::Start() + SimDuration::Days(3);
    bench.HearHome();
    bench.HearRequest(0);
    Assert::IsFalse(bench.Find(HintKind::FirstRequest).has_value());
  }

  TEST_METHOD(TheFirstConvoyShowsUntilItLands)
  {
    StageBBench bench;
    bench.HearHome();
    bench.HearColony();
    CommonLogic::Order cargo;
    cargo.kind = CommonLogic::OrderKind::SendCargo;
    cargo.recipient = StageBBench::HOME;
    cargo.ship = 9;
    cargo.site = bench.marrow;
    cargo.cargoMaterialsTenths = 50;
    cargo.cargoPropellantTenths = 20;
    bench.Record(cargo);
    const std::optional<ChamberlainHint> convoy = bench.Find(HintKind::FirstConvoy);
    if (!convoy.has_value() || !convoy->at.has_value())
    {
      Assert::Fail(L"No convoy hint with a landing.");
      return;
    }
    Assert::IsTrue(convoy->point == HintPoint::Outpost && convoy->to == bench.marrow && convoy->from == bench.cradle && convoy->ship == 9u);
    Assert::IsTrue(convoy->materialsTenths == 50 && convoy->propellantTenths == 20);
    Assert::IsTrue(*convoy->at > bench.now);
    const SimTime lands = *convoy->at;
    bench.now = lands;
    Assert::IsFalse(bench.Find(HintKind::FirstConvoy).has_value(), L"Gone once it lands");
    bench.Record(cargo);
    Assert::IsFalse(bench.Find(HintKind::FirstConvoy).has_value(), L"A second convoy does not bring it back");
  }
};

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
    // Stage B's firsts (SB.11) never show in A's first session.
    for (const HintKind kind : {HintKind::FirstRequest, HintKind::Charter, HintKind::FirstFarReport, HintKind::FirstConvoy})
    {
      Assert::IsFalse(bench.Saw(kind), L"A stage B hint in stage A's first session");
    }
    const std::string measured = "SA.7: a newcomer on the hints reaches D50's first session " +
                                 CommonLogic::FormatDuration(reached.value_or(SimTime::Start()) - SimTime::Start()) + " after the start; " +
                                 lines[1];
    Logger::WriteMessage(measured.c_str());
    bench.Clean();
  }

  // SB.12's acceptance (MvpPlan): a newcomer on the hints plays the run A began through B's last day,
  // day 28 (D212), and the logs G1B reads come out of it. Three visits a day, of ten minutes, at 08:00,
  // 13:00 and 20:00 for a player an hour ahead of UTC, the first at 20:00 on day 1. The game is closed
  // after each visit: the run is saved, its logs written, and restored from the save when the next
  // visit opens it, as the client's is (ADR-035). Visits.csv is written as the client writes it, its
  // decisions counted as GameApp::DecisionsSent counts them. The newcomer does what each shown hint
  // points at, and answers each request card the rail shows. The colony must be founded by day 28,
  // which G1B asks of each player; the rest is measured and logged.
  TEST_METHOD(ANewcomerOnTheHintsFoundsAColonyByDayTwentyEight)
  {
    NewcomerBench bench(L"VectorZeroDayTwentyEightTest");
    // 2026-12-07 18:00 UTC: 19:00 on the run's first day, a Monday, an hour ahead of UTC (ADR-035).
    constexpr std::int64_t RUN_BEGINS_WALL_MILLISECONDS = 1'796'666'400'000;
    constexpr std::int32_t OFFSET_MINUTES = 60;
    constexpr std::int32_t RUN_STARTS_AT_HOUR = 19;
    constexpr std::array<std::int32_t, 3> VISIT_HOURS = {8, 13, 20};
    constexpr std::int32_t LAST_DAY = 28; // B's last (D212)
    constexpr std::int32_t DAYS_PER_WEEK = 7;
    const SimDuration visitLength = SimDuration::Minutes(10);
    const CommonLogic::SimDuration startSinceMonday = CommonLogic::RunStartSinceMonday(bench.run.Brief().system);
    const std::filesystem::path visits = bench.folder / "Visits.csv";
    {
      std::ofstream file(visits, std::ios::binary);
      file << CommonLogic::VisitsHeader() << "\r\n";
    }

    std::uint32_t number = 0;
    std::map<std::int32_t, std::pair<int, int>> visitsAndEmptyByWeek;
    for (std::int32_t day = 1; day <= LAST_DAY; ++day)
    {
      for (const std::int32_t hour : VISIT_HOURS)
      {
        const std::int32_t hoursIn = (day - 1) * 24 + hour - RUN_STARTS_AT_HOUR;
        if (hoursIn < 0)
        {
          continue;
        }
        const SimTime start = SimTime::Start() + SimDuration::Hours(hoursIn);
        const SimTime end = start + visitLength;
        bench.run.CatchUp(start);
        bench.FollowTheBrief();
        bench.Act();
        bench.AnswerRequests();
        bench.run.CatchUp(start + SimDuration::Minutes(5));
        bench.Act();
        bench.AnswerRequests();
        bench.run.CatchUp(end);

        CommonLogic::VisitRecord visit;
        visit.visit = ++number;
        visit.start = start;
        visit.end = end;
        visit.actionsTaken =
          static_cast<std::uint32_t>(std::ranges::count_if(bench.run.View().Orders(),
                                                           [start, end](const CommonLogic::OrderRecord& _record) {
                                                             return _record.order.kind != CommonLogic::OrderKind::AskForDetail &&
                                                                    _record.order.sent >= start && _record.order.sent <= end;
                                                           }));
        visit.wantedThisVisit = true;
        visit.wantsNextVisit = true;
        visit.delayScaleHundredths = bench.run.DelayScaleHundredths();
        visit.startWallMilliseconds = RUN_BEGINS_WALL_MILLISECONDS + (start - SimTime::Start()).InMilliseconds();
        visit.endWallMilliseconds = RUN_BEGINS_WALL_MILLISECONDS + (end - SimTime::Start()).InMilliseconds();
        visit.startUtcOffsetMinutes = OFFSET_MINUTES;
        visit.endUtcOffsetMinutes = OFFSET_MINUTES;
        {
          std::ofstream file(visits, std::ios::binary | std::ios::app);
          file << CommonLogic::FormatVisit(visit, startSinceMonday) << "\r\n";
        }
        std::pair<int, int>& week = visitsAndEmptyByWeek[(day - 1) / DAYS_PER_WEEK + 1];
        ++week.first;
        week.second += visit.actionsTaken == 0 ? 1 : 0;

        // The game is closed, and opened again at the next visit.
        Assert::IsTrue(bench.run.WriteLogs(bench.folder));
        const std::vector<std::byte> saved = bench.run.SaveBytes();
        Assert::IsTrue(bench.run.Restore(saved, bench.run.DelayScaleHundredths()), L"The run's own save was refused");
      }
    }
    bench.run.CatchUp(SimTime::Start() + SimDuration::Hours(LAST_DAY * 24 - RUN_STARTS_AT_HOUR));
    Assert::IsTrue(bench.run.WriteLogs(bench.folder));

    // G1B: a governed colony founded by day 28.
    std::string founded;
    for (const std::string& line : bench.MilestoneLines())
    {
      if (line.starts_with("colony-founded,"))
      {
        founded = line;
      }
    }
    Assert::IsFalse(founded.empty(), L"No colony was founded by day 28");
    for (const HintKind kind : {HintKind::Charter, HintKind::FirstFarReport, HintKind::FirstRequest})
    {
      Assert::IsTrue(bench.Saw(kind), L"A stage B hint never showed");
    }

    // The request rows, by what they say.
    std::map<std::string, int> answers;
    {
      std::ifstream file(bench.folder / GameLogic::CHOICES_FILE_NAME, std::ios::binary);
      std::string line;
      while (std::getline(file, line))
      {
        const std::size_t at = line.find(",request-");
        if (at != std::string::npos)
        {
          const std::size_t from = at + 1;
          ++answers[line.substr(from, line.find(',', from) - from)];
        }
      }
    }
    Assert::IsFalse(answers.empty(), L"No request was answered in the logs");

    std::string measured = "SB.12: a newcomer on the hints through day 28. " + founded + ". Requests answered:";
    for (const auto& [choice, count] : answers)
    {
      measured += " " + choice + " " + std::to_string(count) + ";";
    }
    measured += " Visits and empty visits by week:";
    for (const auto& [week, counts] : visitsAndEmptyByWeek)
    {
      measured += " week " + std::to_string(week) + " " + std::to_string(counts.first) + " and " + std::to_string(counts.second) + ";";
    }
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
