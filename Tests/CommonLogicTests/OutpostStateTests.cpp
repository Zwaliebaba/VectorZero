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

#include <algorithm>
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
    // A Mine on a free site is a second works: at home it may be built, and elsewhere it may not (D392).
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Mine, 4).has_value());
    CommonLogic::OutpostState away = state;
    away.atHome = false;
    Assert::IsTrue(CommonLogic::RefusalFor(away, ModuleKind::Mine, 4) == BuildRefusal::NotAtHome);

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

  // C-66, D389: a batch of parts is made at home, by a Shipyard with a free slot, and takes no berth.
  // A level from the fourth up at home needs its parts, asked last of the shared rules, and a cancel
  // gives them back as D126 gives back goods.
  TEST_METHOD(PartsRulesComeInTheirOrder)
  {
    using CommonLogic::ShipRefusal;
    CommonLogic::OutpostState state = Start();
    state.atHome = false;
    Assert::IsTrue(CommonLogic::PartsRefusalFor(state) == ShipRefusal::NotAtHome);
    state.atHome = true;
    Assert::IsTrue(CommonLogic::PartsRefusalFor(state) == ShipRefusal::ShipyardTooLow);
    state.levels[static_cast<std::size_t>(ModuleKind::Shipyard)] = 1;
    state.berthsUsed = state.Berths();
    Assert::IsFalse(CommonLogic::PartsRefusalFor(state).has_value());
    state.shipQueueLength = CommonLogic::SHIPYARD_QUEUE_SLOTS;
    Assert::IsTrue(CommonLogic::PartsRefusalFor(state) == ShipRefusal::QueueFull);

    CommonLogic::OutpostState home = Start();
    home.researched.fill(true);
    home.levels[static_cast<std::size_t>(ModuleKind::Mine)] = 3;
    home.queuedLevels[static_cast<std::size_t>(ModuleKind::Mine)] = 3;
    Assert::IsTrue(CommonLogic::RefusalFor(home, ModuleKind::Mine, 1) == BuildRefusal::PartsShort);
    home.parts = 1;
    Assert::IsFalse(CommonLogic::RefusalFor(home, ModuleKind::Mine, 1).has_value());
    home.parts = 0;
    home.atHome = false;
    Assert::IsFalse(CommonLogic::RefusalFor(home, ModuleKind::Mine, 1).has_value());

    Assert::AreEqual(2, CommonLogic::PartsRefund(2, false));
    Assert::AreEqual(1, CommonLogic::PartsRefund(2, true));
    Assert::AreEqual(0, CommonLogic::PartsRefund(1, true));
    Assert::IsTrue(CommonLogic::PartsBatchCost(1) == CommonLogic::ModuleCost{20, 0});
    Assert::IsTrue(CommonLogic::PartsBatchCancelRefund(1, true) == CommonLogic::ModuleCost{10, 0});
    Assert::AreEqual(0, CommonLogic::PartsBatchSize(0));
    Assert::AreEqual(1, CommonLogic::PartsBatchSize(1));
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

  // D392: at home a second works stands on a site of its own. The kind's level is the highest of its
  // works, each site answers for the works on it, and an order names a works by its site.
  TEST_METHOD(ASecondMineAnswersByItsSite)
  {
    CommonLogic::OutpostState state = Start();
    state.extraWorks[0] = {ModuleKind::Mine, 1, 1, 4};
    state.extraWorksCount = 1;
    Assert::AreEqual(1, state.Level(ModuleKind::Mine));
    Assert::AreEqual(2, state.CountOf(ModuleKind::Mine));
    Assert::AreEqual(1, state.CountOf(ModuleKind::IceWorks));
    Assert::IsTrue(state.ModuleAt(4) == ModuleKind::Mine);
    Assert::AreEqual(1, state.LevelAt(4));
    Assert::AreEqual(0, state.LevelAt(3));
    Assert::IsTrue(state.SiteOf(ModuleKind::Mine) == 1, L"the first's");
    Assert::AreEqual(4, state.SitesUsed());
    Assert::AreEqual(2 + CommonLogic::StaffFor(ModuleKind::Mine, 1), state.StaffNeeded());

    Assert::IsTrue(state.TargetOf(ModuleKind::Mine, 4) == CommonLogic::BuildTarget{1, 1, 4, true, true});
    Assert::IsTrue(state.TargetOf(ModuleKind::Mine, 1) == CommonLogic::BuildTarget{1, 1, 1, false, true});
    Assert::IsTrue(state.TargetOf(ModuleKind::Mine, 3) == CommonLogic::BuildTarget{0, 0, 3, true, true}, L"a third");
    Assert::IsFalse(state.TargetOf(ModuleKind::Mine, std::nullopt).named);
    Assert::AreEqual(2, state.NextLevel(ModuleKind::Mine, 4));
    Assert::AreEqual(1, state.NextLevel(ModuleKind::Mine, 3));

    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Mine, 4).has_value());
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Mine, 1).has_value());
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, std::nullopt) == BuildRefusal::SiteNeeded);
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::IceWorks, std::nullopt).has_value(), L"one Ice works, named alone");
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, 2) == BuildRefusal::SiteOccupied);

    // The second's next level queued: it is refused again, and the first is not.
    state.extraWorks[0].queuedLevel = 2;
    state.queueLength = 1;
    Assert::AreEqual(2, state.QueuedLevel(ModuleKind::Mine));
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, 4) == BuildRefusal::AlreadyQueued);
    Assert::IsFalse(CommonLogic::RefusalFor(state, ModuleKind::Mine, 1).has_value());
  }

  // The site an order carries for a tap (D85, D392): a works' always, a new module's, and none for an
  // upgrade of any other kind.
  TEST_METHOD(AnOrderCarriesAWorksSiteAlways)
  {
    CommonLogic::OutpostState state = Start();
    state.extraWorks[0] = {ModuleKind::Mine, 1, 1, 4};
    state.extraWorksCount = 1;
    Assert::IsTrue(CommonLogic::OrderSiteFor(state, ModuleKind::Mine, 1) == 1);
    Assert::IsTrue(CommonLogic::OrderSiteFor(state, ModuleKind::Mine, 4) == 4);
    Assert::IsTrue(CommonLogic::OrderSiteFor(state, ModuleKind::Mine, 3) == 3, L"a third on a free site, at home");
    Assert::IsTrue(CommonLogic::OrderSiteFor(state, ModuleKind::Lab, 3) == 3);
    Assert::IsFalse(CommonLogic::OrderSiteFor(state, ModuleKind::Command, 0).has_value());
    Assert::IsFalse(CommonLogic::OrderSiteFor(state, ModuleKind::Defenses, std::nullopt).has_value());

    // Away from home, a free site's Mine is the one that stands.
    CommonLogic::OutpostState away = Start();
    away.atHome = false;
    Assert::IsTrue(CommonLogic::OrderSiteFor(away, ModuleKind::Mine, 3) == 1);
    Assert::IsTrue(CommonLogic::OrderSiteFor(away, ModuleKind::Mine, 1) == 1);
  }

  // A report carries the works beyond the first, and the site of a build of one, behind flags: the
  // bytes they add are theirs alone, and it reads back as it was written (D392, ADR-065's way).
  TEST_METHOD(AReportCarriesASecondWorksAndItsBuild)
  {
    const auto bytesOf = [](CommonLogic::OutpostReport _report)
    {
      auto writer = NeuronCore::SaveArchive::ForWriting();
      _report.Serialize(writer);
      return writer.Bytes();
    };
    const CommonLogic::OutpostReport plain = Report();
    CommonLogic::OutpostReport original = plain;
    original.state.extraWorks[0] = {ModuleKind::Mine, 1, 2, 4};
    original.state.extraWorks[1] = {ModuleKind::IceWorks, 0, 1, 5};
    original.state.extraWorksCount = 2;
    CommonLogic::QueuedBuildReport second = original.queue.front();
    second.site = 4;
    original.queue.push_back(second);

    const std::vector<std::byte> written = bytesOf(original);
    auto reader = NeuronCore::SaveArchive::ForReading(written);
    CommonLogic::OutpostReport restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored == original);

    // The same report with the build but no site, and no works beyond the first, is shorter by the
    // count and the two works, and the build's site.
    constexpr std::size_t WORKS_BYTES = 1 + 4 + 4 + 1;
    CommonLogic::OutpostReport unflagged = plain;
    unflagged.queue.push_back(plain.queue.front());
    Assert::AreEqual(bytesOf(unflagged).size() + 1 + 2 * WORKS_BYTES + 1, written.size());
  }

  // C-66: the parts the home holds, and a batch in the Shipyard's queue, ride behind flags: a report
  // without them is written as before, and one with them reads back as it was written.
  TEST_METHOD(AReportCarriesThePartsAndABatch)
  {
    const auto bytesOf = [](CommonLogic::OutpostReport _report)
    {
      auto writer = NeuronCore::SaveArchive::ForWriting();
      _report.Serialize(writer);
      return writer.Bytes();
    };
    const CommonLogic::OutpostReport plain = Report();
    CommonLogic::OutpostReport original = plain;
    original.state.parts = 3;
    CommonLogic::QueuedShipReport batch;
    batch.parts = 1;
    batch.finishes = original.asOf + CommonLogic::PartsBatchDuration();
    batch.refund = CommonLogic::PartsBatchCost(1);
    original.ships.push_back(batch);

    const std::vector<std::byte> written = bytesOf(original);
    auto reader = NeuronCore::SaveArchive::ForReading(written);
    CommonLogic::OutpostReport restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored == original);

    // Without the parts, and with a ship in the batch's place, it is shorter by the two counts.
    CommonLogic::OutpostReport unflagged = plain;
    batch.parts = 0;
    unflagged.ships.push_back(batch);
    Assert::AreEqual(bytesOf(unflagged).size() + 4 + 4, written.size());

    // A batch of no parts, flagged, is refused: its count follows its kind byte.
    batch.parts = 1;
    auto entryWriter = NeuronCore::SaveArchive::ForWriting();
    batch.Serialize(entryWriter);
    std::vector<std::byte> empty = entryWriter.Bytes();
    Assert::IsTrue(empty[0] == std::byte{CommonLogic::PARTS_BATCH_FLAG} && empty[1] == std::byte{1});
    empty[1] = std::byte{0};
    auto refusing = NeuronCore::SaveArchive::ForReading(empty);
    CommonLogic::QueuedShipReport refused;
    refused.Serialize(refusing);
    Assert::IsFalse(refusing.IsGood());
  }

  // D379, C-60: an Array earns its looks exactly, however often it is asked, though a day does not
  // divide into fourteen; it holds a day's worth, and none below level 1. A reading at Array 1 is a word.
  TEST_METHOD(LooksAreEarnedExactlyAndAReadingFollowsTheArraysLevel)
  {
    const CommonLogic::SimTime start = CommonLogic::SimTime::Start();
    const CommonLogic::SimDuration half = CommonLogic::SimDuration::Hours(12);
    const CommonLogic::Looks once = CommonLogic::LooksAt({0, 0, start}, 4, start + half);
    Assert::AreEqual(7, once.held);
    CommonLogic::Looks often{0, 0, start};
    for (CommonLogic::SimTime at = start; at < start + half;)
    {
      at = std::min(start + half, at + CommonLogic::SimDuration::Milliseconds(1'000'003));
      often = CommonLogic::LooksAt(often, 4, at);
    }
    Assert::IsTrue(once == often, L"asked often or once, the same");
    Assert::AreEqual(14, CommonLogic::LooksAt(once, 4, start + CommonLogic::SimDuration::Days(3)).held);
    Assert::AreEqual(0, CommonLogic::LooksAt({0, 0, start}, 0, start + CommonLogic::SimDuration::Days(3)).held);
    Assert::AreEqual(8, CommonLogic::LooksHeldAtMost(1));

    Assert::IsTrue(CommonLogic::ReadingWordOf(849) == CommonLogic::ReadingWord::Poor);
    Assert::IsTrue(CommonLogic::ReadingWordOf(850) == CommonLogic::ReadingWord::Fair);
    Assert::IsTrue(CommonLogic::ReadingWordOf(1149) == CommonLogic::ReadingWord::Fair);
    Assert::IsTrue(CommonLogic::ReadingWordOf(1150) == CommonLogic::ReadingWord::Rich);
    Assert::AreEqual(1300, CommonLogic::ReadingOf(1234, 1));
    Assert::AreEqual(1234, CommonLogic::ReadingOf(1234, 2));
  }
};

} // namespace CommonLogicTests
