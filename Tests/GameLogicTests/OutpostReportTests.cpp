#include "pch.h"

#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "OutpostState.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "StartingOutpost.h"
#include "Universe.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BuildRefusal;
using CommonLogic::ModuleKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t REPORT_SEED = 20261207;
constexpr std::uint64_t REPORT_STREAM = 1;
constexpr CommonLogic::EmpireId REPORT_EMPIRE{0};

/// A seat at home, then D94's outpost on an Arden body beside it (SA.4 places it on Cradle): the seat
/// hears the outpost from its first report.
struct Home
{
  GameLogic::Universe universe{REPORT_SEED, REPORT_STREAM};
  CommonLogic::SeatId seat;
  GameLogic::StartingOutpost start;
  SimTime now;

  Home()
  {
    const std::optional<CommonLogic::BodyId> halla = universe.System().FindBody("Halla");
    if (!halla.has_value())
    {
      throw std::logic_error("Arden has no Halla.");
    }
    const std::optional<CommonLogic::SeatId> added = universe.AddSeat(REPORT_EMPIRE, *halla);
    const std::optional<GameLogic::StartingOutpost> outpost = GameLogic::AddStartingOutpost(universe, REPORT_EMPIRE, *halla);
    if (!added.has_value() || !outpost.has_value())
    {
      throw std::logic_error("The seat or the outpost was refused.");
    }
    seat = *added;
    start = *outpost;
    Wait(SimDuration::Seconds(1));
  }

  void Wait(SimDuration _duration)
  {
    now = now + _duration;
    static_cast<void>(universe.AdvanceTo(now));
  }

  [[nodiscard]] const CommonLogic::OutpostReport& Report() const
  {
    const CommonLogic::OutpostReading* reading = universe.View(seat).FindOutpost(start.outpost);
    if (reading == nullptr)
    {
      throw std::logic_error("The seat has no report of the outpost.");
    }
    return reading->report;
  }

  /// Sends the seat's order to build _kind, a new module on _site, and waits for it to land and be answered.
  [[nodiscard]] const CommonLogic::OrderRecord& Build(ModuleKind _kind, std::int32_t _site = CommonLogic::NO_SITE)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Build;
    request.recipient = start.region;
    request.outpost = start.outpost;
    request.module = _kind;
    request.outpostSite = _site;
    return Send(request);
  }

  [[nodiscard]] const CommonLogic::OrderRecord& Cancel(ModuleKind _kind)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::CancelBuild;
    request.recipient = start.region;
    request.outpost = start.outpost;
    request.module = _kind;
    return Send(request);
  }

private:
  [[nodiscard]] const CommonLogic::OrderRecord& Send(const CommonLogic::OrderRequest& _request)
  {
    const std::optional<std::uint64_t> order = universe.Submit(seat, _request);
    if (!order.has_value())
    {
      throw std::logic_error("The order could not be drafted.");
    }
    Wait(SimDuration::Seconds(2));
    const CommonLogic::OrderRecord* record = universe.View(seat).FindOrder(*order);
    if (record == nullptr)
    {
      throw std::logic_error("The seat has no record of its order.");
    }
    return *record;
  }
};

[[nodiscard]] const CommonLogic::QueuedBuildReport* Queued(const CommonLogic::OutpostReport& _report, ModuleKind _kind)
{
  for (const CommonLogic::QueuedBuildReport& build : _report.queue)
  {
    if (build.kind == _kind)
    {
      return &build;
    }
  }
  return nullptr;
}

} // namespace

// The base view's path to the outpost (SA.5, ADR-034): what the outpost reports to the seat, and the
// seat's orders to build and to cancel, which travel as any order does.
TEST_CLASS(OutpostReportTests)
{
public:
  TEST_METHOD(TheSeatHearsItsOutpostLiveAtHome)
  {
    Home home;
    const CommonLogic::OutpostReport& report = home.Report();
    Assert::AreEqual(1, report.state.Level(ModuleKind::Command));
    Assert::AreEqual(1, report.state.Level(ModuleKind::Mine));
    Assert::AreEqual(1, report.state.Level(ModuleKind::IceWorks));
    Assert::IsTrue(report.state.SiteOf(ModuleKind::Command) == 0 && report.state.SiteOf(ModuleKind::Mine) == 1 &&
                   report.state.SiteOf(ModuleKind::IceWorks) == 2);
    Assert::AreEqual(6, report.state.Sites());
    Assert::IsTrue(report.queue.empty());
    const CommonLogic::StoreReport* materials = report.Store(CommonLogic::Resource::Materials);
    Assert::IsTrue(materials != nullptr);
    Assert::AreEqual(home.universe.PoolAmountTenths(home.start.materials), materials->amountTenths);
    Assert::AreEqual(home.universe.PoolLimitTenths(home.start.materials), materials->limitTenths);
    Assert::IsFalse(materials->full);
    // Nothing has changed since it was sent: what the server would send now differs only in its time.
    CommonLogic::OutpostReport now = home.universe.OutpostReportOf(home.start.outpost);
    Assert::IsTrue(report.asOf < now.asOf);
    now.asOf = report.asOf;
    Assert::IsTrue(report == now);
  }

  TEST_METHOD(ABuildOrderQueuesTheBuildAndTheReportShowsIt)
  {
    Home home;
    const std::int64_t before = home.universe.PoolAmountTenths(home.start.materials);
    const CommonLogic::OrderRecord& record = home.Build(ModuleKind::Lab, 3);
    Assert::IsTrue(record.resultKnown.has_value());
    Assert::IsFalse(record.lapsed);
    Assert::IsFalse(record.refusal.has_value());

    const CommonLogic::OutpostReport& report = home.Report();
    const CommonLogic::QueuedBuildReport* lab = Queued(report, ModuleKind::Lab);
    Assert::IsTrue(lab != nullptr);
    Assert::AreEqual(1, lab->level);
    Assert::IsTrue(lab->done.has_value() && lab->finishes == *lab->done);
    Assert::IsTrue(report.state.SiteOf(ModuleKind::Lab) == 3);
    Assert::IsTrue(lab->refund == CommonLogic::CancelRefund(ModuleKind::Lab, 1, true));
    Assert::AreEqual(before - CommonLogic::BuildCost(ModuleKind::Lab, 1).materialsTenths,
                     report.Store(CommonLogic::Resource::Materials)->amountTenths);
    // The client asks the same rules of the report and is told what the server would say.
    Assert::IsTrue(CommonLogic::RefusalFor(report.state, ModuleKind::Lab, 3) == BuildRefusal::AlreadyQueued);
  }

  TEST_METHOD(AWaitingBuildFinishesAfterTheOneBeforeIt)
  {
    // Command 1 has one crew: the Lab waits for Mine 2.
    Home home;
    static_cast<void>(home.Build(ModuleKind::Mine));
    static_cast<void>(home.Build(ModuleKind::Lab, 3));
    const CommonLogic::OutpostReport& report = home.Report();
    const CommonLogic::QueuedBuildReport* mine = Queued(report, ModuleKind::Mine);
    const CommonLogic::QueuedBuildReport* lab = Queued(report, ModuleKind::Lab);
    Assert::IsTrue(mine != nullptr && lab != nullptr);
    Assert::IsTrue(mine->done.has_value());
    Assert::IsFalse(lab->done.has_value());
    Assert::IsTrue(mine->done.has_value() && lab->finishes == *mine->done + CommonLogic::BuildDuration(ModuleKind::Lab, 1));
    Assert::IsTrue(lab->refund == CommonLogic::BuildCost(ModuleKind::Lab, 1));
  }

  TEST_METHOD(ARefusedBuildComesBackWithItsReason)
  {
    Home home;
    const CommonLogic::OrderRecord& occupied = home.Build(ModuleKind::Lab, 1);
    Assert::IsTrue(occupied.lapsed);
    Assert::IsTrue(occupied.refusal == BuildRefusal::SiteOccupied);
    const CommonLogic::OrderRecord& early = home.Build(ModuleKind::Dock, 3);
    Assert::IsTrue(early.refusal == BuildRefusal::NotAllowedYet);
    Assert::IsTrue(home.Report().queue.empty());
  }

  TEST_METHOD(ACancelIsRefundedAndReported)
  {
    Home home;
    const std::int64_t before = home.universe.PoolAmountTenths(home.start.materials);
    static_cast<void>(home.Build(ModuleKind::Lab, 3));
    const CommonLogic::OrderRecord& canceled = home.Cancel(ModuleKind::Lab);
    Assert::IsFalse(canceled.lapsed);
    const CommonLogic::OutpostReport& report = home.Report();
    Assert::IsTrue(report.queue.empty());
    Assert::IsFalse(report.state.SiteOf(ModuleKind::Lab).has_value());
    const CommonLogic::ModuleCost refund = CommonLogic::CancelRefund(ModuleKind::Lab, 1, true);
    Assert::AreEqual(before - CommonLogic::BuildCost(ModuleKind::Lab, 1).materialsTenths + refund.materialsTenths,
                     report.Store(CommonLogic::Resource::Materials)->amountTenths);
    // Nothing is left to cancel.
    Assert::IsTrue(home.Cancel(ModuleKind::Lab).lapsed);
  }

  TEST_METHOD(AFinishedBuildIsReported)
  {
    Home home;
    static_cast<void>(home.Build(ModuleKind::Lab, 3));
    home.Wait(CommonLogic::BuildDuration(ModuleKind::Lab, 1));
    const CommonLogic::OutpostReport& report = home.Report();
    Assert::AreEqual(1, report.state.Level(ModuleKind::Lab));
    Assert::IsTrue(report.queue.empty());
    Assert::IsTrue(report.asOf <= home.now);
  }

  TEST_METHOD(TheClientsRulesAgreeWithTheServersOnEverySite)
  {
    // For every kind and every site from before the first to past the last, the rules the client asks
    // of its report refuse exactly what the server refuses, the stores aside (ADR-034).
    Home home;
    static_cast<void>(home.Build(ModuleKind::Mine));
    const CommonLogic::OutpostReport& report = home.Report();
    for (const ModuleKind kind : {ModuleKind::Command, ModuleKind::Mine, ModuleKind::IceWorks, ModuleKind::Depot, ModuleKind::Habitat,
                                  ModuleKind::Lab, ModuleKind::Shipyard, ModuleKind::Array, ModuleKind::Defenses, ModuleKind::Dock})
    {
      for (std::int32_t site = -2; site <= 7; ++site)
      {
        const std::optional<std::int32_t> given = site == -2 ? std::nullopt : std::optional<std::int32_t>{site};
        // Each side as a code, -1 for none, so that a failure names both reasons.
        const std::optional<BuildRefusal> server = home.universe.BuildRefusalAt(home.start.outpost, kind, given);
        const std::optional<BuildRefusal> client = CommonLogic::RefusalFor(report.state, kind, given);
        const std::int32_t serverCode = server.has_value() && *server != BuildRefusal::GoodsShort ? static_cast<std::int32_t>(*server) : -1;
        const std::int32_t clientCode = client.has_value() ? static_cast<std::int32_t>(*client) : -1;
        const std::wstring what = std::to_wstring(static_cast<int>(kind)) + L" on " + std::to_wstring(site);
        Assert::AreEqual(serverCode, clientCode, what.c_str());
      }
    }
  }
};

} // namespace GameLogicTests
