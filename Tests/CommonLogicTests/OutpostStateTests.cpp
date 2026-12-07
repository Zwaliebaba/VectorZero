#include "pch.h"

#include "Message.h"
#include "Module.h"
#include "OutpostReport.h"
#include "OutpostState.h"
#include "PlaceView.h"
#include "Report.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BuildRefusal;
using CommonLogic::ModuleKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

/// D94's outpost: Command, Mine and Ice works at level 1 on sites 0, 1 and 2, nothing queued, at home
/// and nothing researched.
[[nodiscard]] CommonLogic::OutpostState Start()
{
  CommonLogic::OutpostState state;
  state.atHome = true;
  state.sites.fill(CommonLogic::NO_SITE);
  for (const auto& [kind, site] : {std::pair{ModuleKind::Command, 0}, std::pair{ModuleKind::Mine, 1}, std::pair{ModuleKind::IceWorks, 2}})
  {
    state.levels[static_cast<std::size_t>(kind)] = 1;
    state.queuedLevels[static_cast<std::size_t>(kind)] = 1;
    state.sites[static_cast<std::size_t>(kind)] = site;
  }
  return state;
}

[[nodiscard]] CommonLogic::OutpostReport Report()
{
  CommonLogic::OutpostReport report;
  report.outpost = 2;
  report.body = CommonLogic::BodyId{5};
  report.region = CommonLogic::PlaceId{3};
  report.asOf = SimTime::Start() + SimDuration::Minutes(10);
  report.state = Start();
  report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::DeepArray)] = true;
  report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::ReliefStandingOrder)] = true;
  report.state.queuedLevels[static_cast<std::size_t>(ModuleKind::Mine)] = 2;
  report.state.queueLength = 1;
  report.queue.push_back({ModuleKind::Mine, 2, report.asOf + SimDuration::Minutes(11), report.asOf + SimDuration::Minutes(11),
                          CommonLogic::CancelRefund(ModuleKind::Mine, 2, true)});
  report.stores.push_back({CommonLogic::Resource::Materials, 980, 1'500, 300, 60, false});
  report.stores.push_back({CommonLogic::Resource::Propellant, 600, 600, 150, 10, true});
  // The Shipyard and the ships (SA.3): one under way and one waiting, one docked and one flying.
  report.state.shipQueueLength = 2;
  report.state.berthsUsed = 4;
  report.ships.push_back({CommonLogic::ShipKind::Survey, report.asOf + SimDuration::Minutes(20), report.asOf + SimDuration::Minutes(20),
                          CommonLogic::ShipCancelRefund(CommonLogic::ShipKind::Survey, true)});
  report.ships.push_back({CommonLogic::ShipKind::Settler, std::nullopt, report.asOf + SimDuration::Hours(7),
                          CommonLogic::ShipCost(CommonLogic::ShipKind::Settler)});
  report.fleet.push_back({4,
                          CommonLogic::ShipKind::Guard,
                          CommonLogic::ShipStatus::Docked,
                          CommonLogic::BodyId{5},
                          {},
                          std::nullopt,
                          CommonLogic::ShipErrand::Move});
  report.fleet.push_back({6, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Flying, CommonLogic::BodyId{5}, CommonLogic::BodyId{8},
                          report.asOf + SimDuration::Hours(3), CommonLogic::ShipErrand::Survey});
  return report;
}

} // namespace

// The rules of an outpost's builds, as both halves ask them (ADR-034), and the report that carries an
// outpost to the seats.
TEST_CLASS(OutpostStateTests)
{
public:
  TEST_METHOD(TheStartAnswersAsD94Has)
  {
    const CommonLogic::OutpostState state = Start();
    Assert::AreEqual(6, state.Sites());
    Assert::AreEqual(3, state.SitesUsed());
    Assert::AreEqual(2, state.StaffNeeded());
    Assert::AreEqual(6, state.StaffHoused());
    Assert::AreEqual(2, state.QueueSlots());
    Assert::AreEqual(1, state.Crews());
    Assert::IsTrue(state.ModuleAt(1) == ModuleKind::Mine);
    Assert::IsFalse(state.ModuleAt(3).has_value());
  }

  TEST_METHOD(RefusalsComeInTheirOrder)
  {
    const CommonLogic::OutpostState state = Start();
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Lab, 3).has_value());
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Mine, std::nullopt).has_value());
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Mine, 1).has_value());
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Dock, 3) == BuildRefusal::NotAllowedYet);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Lab, std::nullopt) == BuildRefusal::SiteNeeded);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Lab, 6) == BuildRefusal::SiteOutOfRange);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Lab, 2) == BuildRefusal::SiteOccupied);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, 4) == BuildRefusal::NotItsSite);

    CommonLogic::OutpostState queued = state;
    queued.queuedLevels[static_cast<std::size_t>(ModuleKind::Mine)] = 2;
    queued.queueLength = 1;
    Assert::IsTrue(CommonLogic::RefusalFor(queued, ModuleKind::Mine, 1) == BuildRefusal::AlreadyQueued);
    queued.queueLength = 2;
    Assert::IsTrue(CommonLogic::RefusalFor(queued, ModuleKind::Lab, 3) == BuildRefusal::QueueFull);
  }

  TEST_METHOD(ResearchGatesComeAfterCommandsOwnGate)
  {
    // Command 3, Habitat 1 and a Lab beside D94's modules, the Shipyard and the Array at 2 and
    // Defences at 1, on no site (D131): every gated level is refused for research, ahead of the queue
    // (SA.2, ADR-031).
    CommonLogic::OutpostState state = Start();
    for (const auto& [kind, level, site] : {std::tuple{ModuleKind::Command, 3, 0}, std::tuple{ModuleKind::Habitat, 1, 3},
                                            std::tuple{ModuleKind::Lab, 3, 4}, std::tuple{ModuleKind::Shipyard, 2, 5},
                                            std::tuple{ModuleKind::Array, 2, 6}, std::tuple{ModuleKind::Defenses, 1, CommonLogic::NO_SITE}})
    {
      state.levels[static_cast<std::size_t>(kind)] = level;
      state.queuedLevels[static_cast<std::size_t>(kind)] = level;
      state.sites[static_cast<std::size_t>(kind)] = site;
    }
    state.queueLength = CommonLogic::CommandQueueSlots(3);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Defenses, std::nullopt) == BuildRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Array, std::nullopt) == BuildRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Shipyard, std::nullopt) == BuildRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, std::nullopt) == BuildRefusal::QueueFull);

    // Each item opens its own module and no other; the queue then refuses.
    state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::DeepArray)] = true;
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Array, std::nullopt) == BuildRefusal::QueueFull);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Defenses, std::nullopt) == BuildRefusal::NotResearched);
    state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::DugInDefenses)] = true;
    state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::Freighter)] = true;
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Defenses, std::nullopt) == BuildRefusal::QueueFull);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Shipyard, std::nullopt) == BuildRefusal::QueueFull);

    // Command's own gate comes first: at Command 1, the Dock is not allowed yet, researched or not.
    Assert::IsTrue(CommonLogic::RefusalFor(Start(), ModuleKind::Dock, 3) == BuildRefusal::NotAllowedYet);

    // An upgrade of Defences, researched, ignores a site given with it (D131).
    state.queueLength = 0;
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Defenses, 2).has_value());
  }

  TEST_METHOD(DefensesOneIsNeverRefusedForResearch)
  {
    // D133: at Command 1 with nothing researched, Defences 1 is allowed, at home or away, and
    // Defences 2 then waits.
    CommonLogic::OutpostState state = Start();
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Defenses, 3).has_value());
    state.atHome = false;
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Defenses, 3).has_value());
    state.levels[static_cast<std::size_t>(ModuleKind::Defenses)] = 1;
    state.queuedLevels[static_cast<std::size_t>(ModuleKind::Defenses)] = 1;
    state.levels[static_cast<std::size_t>(ModuleKind::Command)] = 2;
    state.queuedLevels[static_cast<std::size_t>(ModuleKind::Command)] = 2;
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Defenses, std::nullopt) == BuildRefusal::NotResearched);
  }

  TEST_METHOD(ALabStandsAtHomeOnly)
  {
    // D89: away from home a Lab is refused, whatever its site; at home it is not.
    CommonLogic::OutpostState away = Start();
    away.atHome = false;
    Assert::IsTrue(CommonLogic::RefusalFor(away, ModuleKind::Lab, 3) == BuildRefusal::NotAtHome);
    Assert::IsTrue(CommonLogic::RefusalFor(away, ModuleKind::Lab, 1) == BuildRefusal::NotAtHome);
    Assert::IsFalse(CommonLogic::RefusalFor(away, ModuleKind::Mine, 1).has_value());
    Assert::IsFalse(CommonLogic::RefusalFor(Start(), ModuleKind::Lab, 3).has_value());
  }

  // D131 and D133 in the rules both halves ask: Defences take no site, need only Command 1, and a
  // site given with them is ignored, even when every site is taken.
  TEST_METHOD(DefensesTakeNoSiteInTheSharedRules)
  {
    CommonLogic::OutpostState state = Start();
    for (const auto& [kind, site] : {std::pair{ModuleKind::Lab, 3}, std::pair{ModuleKind::Shipyard, 4}, std::pair{ModuleKind::Array, 5}})
    {
      state.levels[static_cast<std::size_t>(kind)] = 1;
      state.queuedLevels[static_cast<std::size_t>(kind)] = 1;
      state.sites[static_cast<std::size_t>(kind)] = site;
    }
    Assert::AreEqual(state.Sites(), state.SitesUsed());
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Depot, std::nullopt) == BuildRefusal::NoFreeSite);
    for (const std::optional<std::int32_t> site :
         {std::optional<std::int32_t>{}, std::optional<std::int32_t>{2}, std::optional<std::int32_t>{9}})
    {
      Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Defenses, site).has_value());
    }

    state.queuedLevels[static_cast<std::size_t>(ModuleKind::Defenses)] = 1;
    state.queueLength = 1;
    Assert::AreEqual(state.Sites(), state.SitesUsed());
    Assert::IsFalse(state.SiteOf(ModuleKind::Defenses).has_value());
  }

  TEST_METHOD(AReportReadsBackAsItWasWritten)
  {
    CommonLogic::OutpostReport original = Report();
    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::OutpostReport restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored == original);
  }

  TEST_METHOD(AReportInAMessageReadsBack)
  {
    CommonLogic::Message original;
    original.id = 7;
    original.recipient = CommonLogic::PlaceId{1};
    original.emitted = SimTime::Start() + SimDuration::Minutes(10);
    original.arrival = original.emitted;
    original.payload = Report();
    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::Message restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored.Kind() == CommonLogic::MessageKind::OutpostReport);
    Assert::IsTrue(std::get<CommonLogic::OutpostReport>(restored.payload) == Report());
  }

  TEST_METHOD(AReportOfAnUnknownModuleIsRefused)
  {
    CommonLogic::OutpostReport original = Report();
    original.queue.front().kind = static_cast<ModuleKind>(CommonLogic::MODULE_KIND_COUNT);
    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::OutpostReport restored;
    restored.Serialize(reader);
    Assert::IsFalse(reader.IsGood());
  }

  TEST_METHOD(ShipRefusalsComeInTheirOrder)
  {
    // SA.3's Shipyard rules, shared by both halves (ADR-034): a trader's ship is never built here,
    // then research, the Shipyard's level, its queue and the berths, in that order.
    using CommonLogic::ShipKind;
    using CommonLogic::ShipRefusal;
    CommonLogic::OutpostState state = Start();
    Assert::IsTrue(CommonLogic::ShipRefusalFor(state, ShipKind::Trader) == ShipRefusal::NotBuiltHere);
    Assert::IsTrue(CommonLogic::ShipRefusalFor(state, ShipKind::Settler) == ShipRefusal::NotResearched);
    Assert::IsTrue(CommonLogic::ShipRefusalFor(state, ShipKind::Survey) == ShipRefusal::ShipyardTooLow);
    state.levels[static_cast<std::size_t>(ModuleKind::Shipyard)] = 1;
    Assert::IsFalse(CommonLogic::ShipRefusalFor(state, ShipKind::Survey).has_value());
    state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::SettlerShip)] = true;
    Assert::IsTrue(CommonLogic::ShipRefusalFor(state, ShipKind::Settler) == ShipRefusal::ShipyardTooLow);
    state.shipQueueLength = CommonLogic::SHIPYARD_QUEUE_SLOTS;
    Assert::IsTrue(CommonLogic::ShipRefusalFor(state, ShipKind::Survey) == ShipRefusal::QueueFull);
    state.shipQueueLength = 0;
    state.berthsUsed = state.Berths();
    Assert::IsTrue(CommonLogic::ShipRefusalFor(state, ShipKind::Survey) == ShipRefusal::NoFreeBerth);
    Assert::AreEqual(CommonLogic::Berths(1, 0), state.Berths());
  }

  TEST_METHOD(AReportOfAnUnknownShipIsRefused)
  {
    CommonLogic::OutpostReport original = Report();
    original.fleet.back().status = static_cast<CommonLogic::ShipStatus>(CommonLogic::SHIP_STATUS_COUNT);
    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::OutpostReport restored;
    restored.Serialize(reader);
    Assert::IsFalse(reader.IsGood());
  }

  TEST_METHOD(ARefusedShipsResultReadsBack)
  {
    CommonLogic::OrderResult original{9, true, std::nullopt, CommonLogic::ShipRefusal::NoFreeBerth, CommonLogic::SendRefusal::NoFlight};
    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::OrderResult restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsFalse(restored.refusal.has_value());
    Assert::IsTrue(restored.shipRefusal == CommonLogic::ShipRefusal::NoFreeBerth &&
                   restored.sendRefusal == CommonLogic::SendRefusal::NoFlight);
  }

  TEST_METHOD(ARefusedBuildsResultReadsBack)
  {
    CommonLogic::OrderResult original{9, true, BuildRefusal::SiteOccupied};
    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::OrderResult restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored.refusal == BuildRefusal::SiteOccupied && restored.lapsed && restored.order == 9);
  }

  TEST_METHOD(AViewKeepsEachOutpostsLatestReport)
  {
    CommonLogic::PlaceView view;
    const auto deliver = [&view](const CommonLogic::OutpostReport& _report)
    {
      CommonLogic::Message message;
      message.payload = _report;
      view.Receive(message, _report.asOf);
    };
    CommonLogic::OutpostReport later = Report();
    CommonLogic::OutpostReport earlier = Report();
    earlier.asOf = later.asOf - SimDuration::Minutes(1);
    earlier.queue.clear();
    CommonLogic::OutpostReport other = Report();
    other.outpost = 0;

    deliver(later);
    deliver(earlier); // sent before, arriving after: it changes nothing
    deliver(other);
    Assert::AreEqual(std::size_t{2}, view.Outposts().size());
    Assert::AreEqual(std::uint32_t{0}, view.Outposts()[0].report.outpost);
    const CommonLogic::OutpostReading* reading = view.FindOutpost(2);
    Assert::IsTrue(reading != nullptr && reading->report == later);
    Assert::IsTrue(view.FindOutpost(1) == nullptr);
  }
};

} // namespace CommonLogicTests
