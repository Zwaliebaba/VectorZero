#include "pch.h"

#include "Flight.h"
#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "OutpostState.h"
#include "PlaceView.h"
#include "Pool.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StartingOutpost.h"
#include "Tuning.h"
#include "Universe.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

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

  /// Sends the seat's order to build _kind on _site, on _field of the ground (C-58).
  [[nodiscard]] const CommonLogic::OrderRecord& BuildOn(ModuleKind _kind, std::int32_t _site, std::int32_t _field)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Build;
    request.recipient = start.region;
    request.outpost = start.outpost;
    request.module = _kind;
    request.outpostSite = _site;
    request.pool = static_cast<std::uint32_t>(_field + 1);
    return Send(request);
  }

  /// Sends the seat's order to move the works on _site, or with none the foot, to _field (C-58).
  [[nodiscard]] const CommonLogic::OrderRecord& Move(std::optional<std::int32_t> _site, std::int32_t _field)
  {
    CommonLogic::OrderRequest request;
    request.kind = _site.has_value() ? CommonLogic::OrderKind::MoveWorks : CommonLogic::OrderKind::MoveFoot;
    request.recipient = start.region;
    request.outpost = start.outpost;
    request.outpostSite = _site.value_or(CommonLogic::NO_SITE);
    request.pool = static_cast<std::uint32_t>(_field + 1);
    return Send(request);
  }

  /// Sends the seat's order to set the works on _site on _run (C-59).
  [[nodiscard]] const CommonLogic::OrderRecord& SetRun(std::int32_t _site, std::int32_t _run)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SetRun;
    request.recipient = start.region;
    request.outpost = start.outpost;
    request.outpostSite = _site;
    request.pool = static_cast<std::uint32_t>(_run);
    return Send(request);
  }

  /// Sends the seat's order to spend a look of the Array on _field (C-60).
  [[nodiscard]] const CommonLogic::OrderRecord& Prospect(std::int32_t _field)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Prospect;
    request.recipient = start.region;
    request.outpost = start.outpost;
    request.pool = static_cast<std::uint32_t>(_field + 1);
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

/// Asserts that, for every kind and every site from before the first to past the last, the rules the
/// client asks of _report refuse exactly what the server refuses at _outpost, the stores aside
/// (ADR-034), the gates of research among them (ADR-031).
void AssertTheRulesAgree(const GameLogic::Universe& _universe, std::uint32_t _outpost, const CommonLogic::OutpostReport& _report)
{
  for (const ModuleKind kind : {ModuleKind::Command, ModuleKind::Mine, ModuleKind::IceWorks, ModuleKind::Depot, ModuleKind::Habitat,
                                ModuleKind::Lab, ModuleKind::Shipyard, ModuleKind::Array, ModuleKind::Defenses, ModuleKind::Dock})
  {
    for (std::int32_t site = -2; site <= 9; ++site)
    {
      const std::optional<std::int32_t> given = site == -2 ? std::nullopt : std::optional<std::int32_t>{site};
      // Each answer as a number, -1 for none, and GoodsShort as none: the client leaves the stores aside.
      const auto code = [](std::optional<BuildRefusal> _refusal)
      { return _refusal.has_value() && *_refusal != BuildRefusal::GoodsShort ? static_cast<int>(*_refusal) : -1; };
      const std::wstring what =
        std::to_wstring(_outpost) + L": " + std::to_wstring(static_cast<int>(kind)) + L" on " + std::to_wstring(site);
      Assert::AreEqual(code(_universe.BuildRefusalAt(_outpost, kind, given)), code(CommonLogic::RefusalFor(_report.state, kind, given)),
                       what.c_str());
    }
  }
}

/// A seat at home on Halla, with a home outpost there at Command 3 beside a Lab 3, Habitat 1, the
/// Shipyard and the Array at 2 and Defences at 1, so that every gate of research stands in a build's
/// way; and an outpost away from home on Brask, in the same region, where a Lab may not stand.
struct GatedHome
{
  GameLogic::Universe universe{REPORT_SEED, REPORT_STREAM};
  CommonLogic::SeatId seat;
  std::uint32_t home = 0;
  std::uint32_t away = 0;
  SimTime now;

  GatedHome()
  {
    const std::optional<CommonLogic::BodyId> halla = universe.System().FindBody("Halla");
    const std::optional<CommonLogic::BodyId> brask = universe.System().FindBody("Brask");
    if (!halla.has_value() || !brask.has_value())
    {
      throw std::logic_error("Arden has no Halla or no Brask.");
    }
    const std::optional<CommonLogic::SeatId> added = universe.AddSeat(REPORT_EMPIRE, *halla);
    const CommonLogic::PlaceId region = universe.AddRegion(REPORT_EMPIRE, *halla);
    const std::uint32_t materials = universe.AddPool(150 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
    const std::uint32_t propellant = universe.AddPool(60 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
    const bool assigned = universe.AssignPool(region, materials) && universe.AssignPool(region, propellant);
    const std::optional<GameLogic::SettlementId> cradle =
      universe.AddSettlement(REPORT_EMPIRE, *halla, region, CommonLogic::SettlementKind::Home, {});
    const std::optional<GameLogic::SettlementId> veil =
      universe.AddSettlement(REPORT_EMPIRE, *brask, region, CommonLogic::SettlementKind::Outpost, {});
    if (!added.has_value() || !assigned || !cradle.has_value() || !veil.has_value())
    {
      throw std::logic_error("The seat, the stores or the settlements were refused.");
    }
    const std::optional<std::uint32_t> homeOutpost =
      universe.AddOutpost({*cradle, 0, 5, GameLogic::ModuleLevels{3, 1, 1, 0, 1, 3, 2, 2, 1, 0}});
    const std::optional<std::uint32_t> awayOutpost =
      universe.AddOutpost({*veil, 2, 4, GameLogic::ModuleLevels{1, 0, 0, 0, 0, 0, 0, 0, 0, 0}});
    if (!homeOutpost.has_value() || !awayOutpost.has_value())
    {
      throw std::logic_error("An outpost was refused.");
    }
    seat = *added;
    home = *homeOutpost;
    away = *awayOutpost;
    Wait(SimDuration::Seconds(1));
  }

  void Wait(SimDuration _duration)
  {
    now = now + _duration;
    static_cast<void>(universe.AdvanceTo(now));
  }

  [[nodiscard]] const CommonLogic::OutpostReport& Report(std::uint32_t _outpost) const
  {
    const CommonLogic::OutpostReading* reading = universe.View(seat).FindOutpost(_outpost);
    if (reading == nullptr)
    {
      throw std::logic_error("The seat has no report of the outpost.");
    }
    return reading->report;
  }

  /// Sends the seat's ship order, as the base view would, and waits for it to land and be answered.
  [[nodiscard]] const CommonLogic::OrderRecord& Ship(CommonLogic::OrderKind _kind, std::uint32_t _outpost,
                                                     CommonLogic::ShipKind _shipKind = CommonLogic::ShipKind::Survey)
  {
    CommonLogic::OrderRequest request;
    request.kind = _kind;
    request.recipient = Report(_outpost).region;
    request.outpost = _outpost;
    request.shipKind = _shipKind;
    return Send(request);
  }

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

/// Asserts that, for every kind of ship, the Shipyard rules the client asks of _report refuse exactly
/// what the server refuses at _outpost, the stores aside (SA.3, ADR-034).
void AssertTheShipRulesAgree(const GameLogic::Universe& _universe, std::uint32_t _outpost, const CommonLogic::OutpostReport& _report)
{
  for (const CommonLogic::ShipKind kind :
       {CommonLogic::ShipKind::Survey, CommonLogic::ShipKind::Settler, CommonLogic::ShipKind::Guard, CommonLogic::ShipKind::Trader})
  {
    const auto code = [](std::optional<CommonLogic::ShipRefusal> _refusal)
    { return _refusal.has_value() && *_refusal != CommonLogic::ShipRefusal::GoodsShort ? static_cast<int>(*_refusal) : -1; };
    const std::wstring what = std::to_wstring(_outpost) + L": ship " + std::to_wstring(static_cast<int>(kind));
    Assert::AreEqual(code(_universe.ShipRefusalAt(_outpost, kind)), code(CommonLogic::ShipRefusalFor(_report.state, kind)), what.c_str());
  }
  // And for a batch of parts (C-66).
  const auto code = [](std::optional<CommonLogic::ShipRefusal> _refusal)
  { return _refusal.has_value() && *_refusal != CommonLogic::ShipRefusal::GoodsShort ? static_cast<int>(*_refusal) : -1; };
  Assert::AreEqual(code(_universe.PartsRefusalAt(_outpost)), code(CommonLogic::PartsRefusalFor(_report.state)));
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

  // C-58: the report carries the home's ground as the rules read it, and its bytes read back as they
  // were written; the client is told PowerShort before the build is sent, as the server says it.
  TEST_METHOD(TheReportCarriesTheGroundAndPowerShortComesBeforeTheBuild)
  {
    Home home;
    const CommonLogic::OutpostReport& report = home.Report();
    Assert::IsTrue(report.state.ground.Has());
    Assert::IsTrue(report.state.ground == home.universe.Outposts()[home.start.outpost].State().ground);
    NeuronCore::SaveArchive written = NeuronCore::SaveArchive::ForWriting();
    CommonLogic::OutpostReport copy = report;
    copy.Serialize(written);
    NeuronCore::SaveArchive reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    CommonLogic::OutpostReport read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd() && read == report);
    // Each works the first expedition left is on the half-day run (C-59).
    for (const CommonLogic::WorksPlace& works : report.state.ground.Works())
    {
      Assert::AreEqual(CommonLogic::FIRST_RUN, works.run);
      Assert::IsTrue(works.runUntil == SimTime::Start() + SimDuration::Minutes(CommonLogic::RUN_MINUTES[CommonLogic::FIRST_RUN]));
    }

    Assert::IsTrue(CommonLogic::RefusalFor(report.state, ModuleKind::Mine, 3) == BuildRefusal::PowerShort);
    Assert::IsTrue(home.Build(ModuleKind::Mine, 3).refusal == BuildRefusal::PowerShort);
    Assert::IsTrue(home.BuildOn(ModuleKind::Mine, 3, 0).refusal == BuildRefusal::FieldTaken);
  }

  // C-58: the orders to move a works and the foot land at the home, and a refusal comes back with its
  // reason.
  TEST_METHOD(ARunOrderSetsTheRunOrIsRefusedWithItsReason)
  {
    Home home;
    // C-59: the order lands at the home and sets the run from then, and the report carries it.
    const CommonLogic::OrderRecord& set = home.SetRun(1, 4);
    Assert::IsFalse(set.refusal.has_value() || set.lapsed);
    home.Wait(SimDuration::Seconds(1));
    const CommonLogic::WorksPlace& works = home.Report().state.ground.works[0];
    Assert::AreEqual(1, works.site);
    Assert::AreEqual(4, works.run);
    Assert::IsTrue(works.runUntil.has_value() && *works.runUntil > home.now + SimDuration::Days(7) - SimDuration::Minutes(1));
    // A refusal says why, as the client's rules do.
    Assert::IsTrue(home.SetRun(1, static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS)).refusal == BuildRefusal::NoSuchRun);
    Assert::IsTrue(CommonLogic::RunRefusalFor(home.Report().state, 1, static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS)) ==
                   BuildRefusal::NoSuchRun);
    Assert::IsTrue(home.SetRun(0, 0).refusal == BuildRefusal::NoWorksThere);
    Assert::IsTrue(home.SetRun(3, 0).refusal == BuildRefusal::NoWorksThere);
    Assert::IsTrue(CommonLogic::RunRefusalFor(home.Report().state, 3, 0) == BuildRefusal::NoWorksThere);
  }

  TEST_METHOD(AProspectOrderReadsAFieldOrIsRefusedWithItsReason)
  {
    Home home;
    // C-60: with no Array there is no look to spend, as the client's rules say before it is sent.
    Assert::IsTrue(CommonLogic::ProspectRefusalFor(home.Report().state, 5, home.now) == BuildRefusal::NoLooks);
    Assert::IsTrue(home.Prospect(5).refusal == BuildRefusal::NoLooks);
    Assert::IsTrue(home.Prospect(40).refusal == BuildRefusal::NoSuchField);

    // A new Array starts with half a day of looks, and one spent reads the field as Array 1 tells it.
    Assert::IsFalse(home.Build(ModuleKind::Array, 3).refusal.has_value());
    home.Wait(CommonLogic::BuildDuration(ModuleKind::Array, 1) + SimDuration::Seconds(1));
    Assert::AreEqual(1, home.Report().state.Level(ModuleKind::Array));
    Assert::AreEqual(4, CommonLogic::LooksAt(home.Report().state.ground.looks, 1, home.now).held);
    const CommonLogic::OrderRecord& read = home.Prospect(5);
    Assert::IsFalse(read.refusal.has_value() || read.lapsed);
    home.Wait(SimDuration::Seconds(1));
    const CommonLogic::GroundState& ground = home.Report().state.ground;
    Assert::AreEqual(3, CommonLogic::LooksAt(ground.looks, 1, home.now).held);
    const std::optional<CommonLogic::FieldReading>& reading = ground.readings[5];
    Assert::IsTrue(reading.has_value());
    const CommonLogic::FieldReading told = reading.value_or(CommonLogic::FieldReading{});
    Assert::IsFalse(told.figure, L"Array 1 gives a word");
    for (const std::int32_t value : {told.oreThousandths, told.iceThousandths})
    {
      Assert::IsTrue(std::ranges::find(CommonLogic::READING_WORD_TAKEN_FOR_THOUSANDTHS, value) !=
                     CommonLogic::READING_WORD_TAKEN_FOR_THOUSANDTHS.end());
    }
    Assert::IsFalse(ground.readings[4].has_value(), L"only the field looked at is read");
  }

  TEST_METHOD(AMoveOrderIsRefusedWithItsReason)
  {
    Home home;
    Assert::IsTrue(home.Move(1, 1).refusal == BuildRefusal::FieldTaken);
    Assert::IsTrue(home.Move(3, 2).refusal == BuildRefusal::NoWorksThere);
    Assert::IsTrue(home.Move(std::nullopt, 0).refusal == BuildRefusal::FieldTaken);
    Assert::IsTrue(home.Move(std::nullopt, 40).refusal == BuildRefusal::NoSuchField);
    // The client's rules say what the server will.
    const std::optional<BuildRefusal> expected = CommonLogic::FootRefusalFor(home.Report().state, 1);
    const CommonLogic::OrderRecord& moved = home.Move(std::nullopt, 1);
    Assert::IsTrue(moved.refusal == expected);
    Assert::AreEqual(expected.has_value(), moved.lapsed);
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
    Assert::IsTrue(lab->finishes == mine->done.value_or(SimTime{}) + CommonLogic::BuildDuration(ModuleKind::Lab, 1));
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
    AssertTheRulesAgree(home.universe, home.start.outpost, home.Report());
  }

  TEST_METHOD(TheClientsResearchGatesAgreeWithTheServers)
  {
    // The gates of research are the shared rules' too (ADR-031): the report carries whether the
    // outpost stands at home and what its empire has researched, so the client refuses a gated level
    // and a Lab away from home exactly as the server does, before and after the research lands.
    GatedHome game;
    const CommonLogic::OutpostReport& home = game.Report(game.home);
    const CommonLogic::OutpostReport& away = game.Report(game.away);
    Assert::IsTrue(home.state.atHome);
    Assert::IsFalse(away.state.atHome);
    Assert::IsTrue(CommonLogic::RefusalFor(home.state, ModuleKind::Defenses, std::nullopt) == BuildRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::RefusalFor(home.state, ModuleKind::Array, std::nullopt) == BuildRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::RefusalFor(home.state, ModuleKind::Shipyard, std::nullopt) == BuildRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::RefusalFor(away.state, ModuleKind::Lab, 3) == BuildRefusal::NotAtHome);
    // D133: Defences 1 is never refused for research, at home or away.
    Assert::IsFalse(CommonLogic::RefusalFor(away.state, ModuleKind::Defenses, std::nullopt) == BuildRefusal::NotResearched);
    AssertTheRulesAgree(game.universe, game.home, home);
    AssertTheRulesAgree(game.universe, game.away, away);

    // Deep array lands: the next report opens Array 3 at home, and the client sees it as the server does.
    Assert::IsTrue(game.universe.OrderResearch(REPORT_EMPIRE, CommonLogic::ResearchItem::DeepArray).has_value());
    game.Wait(CommonLogic::ResearchDuration(CommonLogic::ResearchItem::DeepArray) + SimDuration::Seconds(1));
    Assert::IsTrue(game.universe.IsUnlocked(REPORT_EMPIRE, CommonLogic::ResearchItem::DeepArray));
    const CommonLogic::OutpostReport& later = game.Report(game.home);
    Assert::IsTrue(later.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::DeepArray)]);
    Assert::IsFalse(CommonLogic::RefusalFor(later.state, ModuleKind::Array, std::nullopt) == BuildRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::RefusalFor(later.state, ModuleKind::Defenses, std::nullopt) == BuildRefusal::NotResearched);
    AssertTheRulesAgree(game.universe, game.home, later);
    AssertTheRulesAgree(game.universe, game.away, game.Report(game.away));
  }

  TEST_METHOD(TheClientsShipRulesAgreeWithTheServers)
  {
    // The Shipyard's rules are the shared rules' too (SA.3, ADR-034): the report carries its queue's
    // length and the berths in use, so the client refuses a ship exactly as the server does, at a
    // Shipyard and without one, before and after the queue fills and the research lands.
    GatedHome game;
    const CommonLogic::OutpostReport& home = game.Report(game.home);
    Assert::IsTrue(CommonLogic::ShipRefusalFor(home.state, CommonLogic::ShipKind::Guard) == CommonLogic::ShipRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::ShipRefusalFor(home.state, CommonLogic::ShipKind::Trader) == CommonLogic::ShipRefusal::NotBuiltHere);
    Assert::IsFalse(CommonLogic::ShipRefusalFor(home.state, CommonLogic::ShipKind::Survey).has_value());
    AssertTheShipRulesAgree(game.universe, game.home, home);
    AssertTheShipRulesAgree(game.universe, game.away, game.Report(game.away));

    // Two survey ships fill the queue: the next is refused for it, by both halves.
    Assert::IsFalse(game.Ship(CommonLogic::OrderKind::BuildShip, game.home).lapsed);
    Assert::IsFalse(game.Ship(CommonLogic::OrderKind::BuildShip, game.home).lapsed);
    const CommonLogic::OutpostReport& full = game.Report(game.home);
    Assert::AreEqual(2, full.state.shipQueueLength);
    Assert::AreEqual(2, full.state.berthsUsed);
    Assert::IsTrue(CommonLogic::ShipRefusalFor(full.state, CommonLogic::ShipKind::Survey) == CommonLogic::ShipRefusal::QueueFull);
    AssertTheShipRulesAgree(game.universe, game.home, full);

    // Guard ship lands: the next report opens it, and both halves agree again.
    Assert::IsTrue(game.universe.OrderResearch(REPORT_EMPIRE, CommonLogic::ResearchItem::GuardShip).has_value());
    game.Wait(CommonLogic::ResearchDuration(CommonLogic::ResearchItem::GuardShip) + SimDuration::Seconds(1));
    AssertTheShipRulesAgree(game.universe, game.home, game.Report(game.home));
  }

  TEST_METHOD(AShipOrderQueuesTheShipAndARefusalComesBackWithItsReason)
  {
    GatedHome game;
    const std::int64_t before = game.Report(game.home).Store(CommonLogic::Resource::Materials)->amountTenths;
    const CommonLogic::OrderRecord& ordered = game.Ship(CommonLogic::OrderKind::BuildShip, game.home);
    Assert::IsTrue(ordered.resultKnown.has_value());
    Assert::IsFalse(ordered.lapsed || ordered.shipRefusal.has_value());
    const CommonLogic::OutpostReport& report = game.Report(game.home);
    Assert::AreEqual(std::size_t{1}, report.ships.size());
    Assert::IsTrue(report.ships[0].kind == CommonLogic::ShipKind::Survey && report.ships[0].done.has_value());
    Assert::IsTrue(report.ships[0].finishes == report.ships[0].done.value_or(SimTime{}));
    Assert::IsTrue(report.ships[0].refund == CommonLogic::ShipCancelRefund(CommonLogic::ShipKind::Survey, true));
    Assert::AreEqual(before - CommonLogic::ShipCost(CommonLogic::ShipKind::Survey).materialsTenths,
                     report.Store(CommonLogic::Resource::Materials)->amountTenths);

    // A settler needs its research; the outpost away has no Shipyard.
    Assert::IsTrue(game.Ship(CommonLogic::OrderKind::BuildShip, game.home, CommonLogic::ShipKind::Settler).shipRefusal ==
                   CommonLogic::ShipRefusal::NotResearched);
    Assert::IsTrue(game.Ship(CommonLogic::OrderKind::BuildShip, game.away).shipRefusal == CommonLogic::ShipRefusal::ShipyardTooLow);
    Assert::AreEqual(std::size_t{1}, game.Report(game.home).ships.size());
  }

  // C-66: an order for parts queues a batch in the home's Shipyard beside the ships, reported with its
  // count and its refund; away from home it is refused, and the count reaches the report when the
  // batch is done.
  TEST_METHOD(AnOrderForPartsQueuesABatchOrIsRefusedWithItsReason)
  {
    GatedHome game;
    const CommonLogic::OrderRecord& ordered = game.Ship(CommonLogic::OrderKind::BuildParts, game.home);
    Assert::IsFalse(ordered.lapsed || ordered.shipRefusal.has_value());
    const CommonLogic::OutpostReport& report = game.Report(game.home);
    Assert::AreEqual(std::size_t{1}, report.ships.size());
    Assert::AreEqual(1, report.ships[0].parts);
    Assert::IsTrue(report.ships[0].refund == CommonLogic::PartsBatchCancelRefund(1, true));
    Assert::AreEqual(0, report.state.parts);
    Assert::IsTrue(game.Ship(CommonLogic::OrderKind::BuildParts, game.away).shipRefusal == CommonLogic::ShipRefusal::NotAtHome);
    game.Wait(CommonLogic::PartsBatchDuration());
    Assert::AreEqual(1, game.Report(game.home).state.parts);
    Assert::IsTrue(game.Report(game.home).ships.empty());
  }

  TEST_METHOD(AShipOrderIsCanceledAndAShipIsSent)
  {
    GatedHome game;
    // A second survey ship waits behind the first: canceling it gives all of it back (D126).
    static_cast<void>(game.Ship(CommonLogic::OrderKind::BuildShip, game.home));
    static_cast<void>(game.Ship(CommonLogic::OrderKind::BuildShip, game.home));
    const CommonLogic::OutpostReport& two = game.Report(game.home);
    Assert::AreEqual(std::size_t{2}, two.ships.size());
    Assert::IsFalse(two.ships[1].done.has_value());
    Assert::IsTrue(two.ships[1].finishes ==
                   two.ships[0].done.value_or(SimTime{}) + CommonLogic::ShipBuildDuration(CommonLogic::ShipKind::Survey));
    CommonLogic::OrderRequest cancel;
    cancel.kind = CommonLogic::OrderKind::CancelShip;
    cancel.recipient = two.region;
    cancel.outpost = game.home;
    cancel.shipPlace = 1;
    Assert::IsFalse(game.Send(cancel).lapsed);
    Assert::AreEqual(std::size_t{1}, game.Report(game.home).ships.size());
    Assert::IsTrue(game.Send(cancel).lapsed); // nothing at that place now

    // The first is built: the report has it docked at home; sent to survey Tuve, it is reported
    // flying there, and docked there once it lands. Brask holds an outpost of its own empire, so
    // there is nothing there to survey (D233).
    game.Wait(CommonLogic::ShipBuildDuration(CommonLogic::ShipKind::Survey));
    const CommonLogic::OutpostReport& built = game.Report(game.home);
    Assert::IsTrue(built.ships.empty());
    Assert::AreEqual(std::size_t{1}, built.fleet.size());
    const CommonLogic::ShipReport ship = built.fleet[0];
    Assert::IsTrue(ship.kind == CommonLogic::ShipKind::Survey && ship.status == CommonLogic::ShipStatus::Docked);
    Assert::IsTrue(ship.body == built.body);
    const CommonLogic::BodyId brask = game.universe.System().FindBody("Brask").value_or(CommonLogic::BodyId{});
    const CommonLogic::BodyId tuve = game.universe.System().FindBody("Tuve").value_or(CommonLogic::BodyId{});

    CommonLogic::OrderRequest found;
    found.kind = CommonLogic::OrderKind::SendShip;
    found.recipient = built.region;
    found.ship = ship.ship;
    found.site = tuve;
    found.errand = CommonLogic::ShipErrand::Found;
    Assert::IsTrue(game.Send(found).sendRefusal == CommonLogic::SendRefusal::WrongKind);

    CommonLogic::OrderRequest survey = found;
    survey.errand = CommonLogic::ShipErrand::Survey;
    CommonLogic::OrderRequest ownOutpost = survey;
    ownOutpost.site = brask;
    Assert::IsTrue(game.Send(ownOutpost).sendRefusal == CommonLogic::SendRefusal::Settled);
    const CommonLogic::OrderRecord& sent = game.Send(survey);
    Assert::IsFalse(sent.lapsed || sent.sendRefusal.has_value());
    const CommonLogic::OutpostReport& flying = game.Report(game.home);
    Assert::AreEqual(std::size_t{1}, flying.fleet.size());
    Assert::IsTrue(flying.fleet[0].status == CommonLogic::ShipStatus::Flying && flying.fleet[0].to == tuve);
    Assert::IsTrue(flying.fleet[0].errand == CommonLogic::ShipErrand::Survey && flying.fleet[0].ends.has_value());
    game.Wait(flying.fleet[0].ends.value_or(game.now) - game.now + SimDuration::Minutes(1));
    const CommonLogic::OutpostReport& landed = game.Report(game.home);
    Assert::IsTrue(landed.fleet[0].status == CommonLogic::ShipStatus::Docked && landed.fleet[0].body == tuve);
  }

  // SB.8, D251: a ship in flight is reported with when it left, and the seat plans its flight again
  // from that to the same landing (ADR-065).
  TEST_METHOD(AShipInFlightIsReportedWithItsDeparture)
  {
    GatedHome game;
    static_cast<void>(game.Ship(CommonLogic::OrderKind::BuildShip, game.home));
    game.Wait(CommonLogic::ShipBuildDuration(CommonLogic::ShipKind::Survey) + SimDuration::Seconds(2));
    const CommonLogic::OutpostReport& built = game.Report(game.home);
    Assert::AreEqual(std::size_t{1}, built.fleet.size());
    Assert::IsFalse(built.fleet[0].departs.has_value(), L"docked, it has none");
    CommonLogic::OrderRequest survey;
    survey.kind = CommonLogic::OrderKind::SendShip;
    survey.recipient = built.region;
    survey.ship = built.fleet[0].ship;
    survey.site = game.universe.System().FindBody("Tuve").value_or(CommonLogic::BodyId{});
    survey.errand = CommonLogic::ShipErrand::Survey;
    Assert::IsFalse(game.Send(survey).sendRefusal.has_value());
    const CommonLogic::ShipReport flying = game.Report(game.home).fleet[0];
    Assert::IsTrue(flying.status == CommonLogic::ShipStatus::Flying && flying.departs.has_value());
    const std::optional<CommonLogic::Flight> planned =
      CommonLogic::PlanFlight(game.universe.System(), flying.body, flying.to, flying.departs.value_or(SimTime{}),
                              {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Survey), std::nullopt});
    Assert::IsTrue(planned.has_value() && flying.ends == planned->arrival);
  }

  // ADR-065: a ship's departure rides on its status byte, so a report without one is written byte for
  // byte as stage A wrote it, and one with it is read back whole.
  TEST_METHOD(AShipsDepartureKeepsStageAsBytesWithoutIt)
  {
    CommonLogic::ShipReport ship{7,
                                 CommonLogic::ShipKind::Survey,
                                 CommonLogic::ShipStatus::Flying,
                                 CommonLogic::BodyId{1},
                                 CommonLogic::BodyId{2},
                                 SimTime::Milliseconds(90'000),
                                 CommonLogic::ShipErrand::Survey};
    const auto written = [](CommonLogic::ShipReport _ship)
    {
      NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
      _ship.Serialize(archive);
      return archive.Bytes();
    };
    // Stage A's layout: id, kind, status, from, to, the landing, the errand.
    const std::vector<std::byte> without = written(ship);
    Assert::AreEqual(std::size_t{20}, without.size());
    Assert::IsTrue(without[5] == std::byte{1});

    ship.departs = SimTime::Milliseconds(30'000);
    const std::vector<std::byte> with = written(ship);
    Assert::AreEqual(std::size_t{28}, with.size());
    Assert::IsTrue(with[5] == std::byte{0x81});
    NeuronCore::SaveArchive reader = NeuronCore::SaveArchive::ForReading(with);
    CommonLogic::ShipReport read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(read == ship);
  }
};

} // namespace GameLogicTests
