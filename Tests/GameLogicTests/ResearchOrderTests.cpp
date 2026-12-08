#include "pch.h"

#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Pool.h"
#include "Research.h"
#include "ResearchReport.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Universe.h"
#include "World.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ResearchItem;
using CommonLogic::ResearchRefusal;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t ORDER_SEED = 20261208;
constexpr std::uint64_t ORDER_STREAM = 1;
constexpr CommonLogic::EmpireId ORDER_EMPIRE{0};

/// A home outpost on Halla with a Lab 3 and full stores, its region holding a second outpost on Brask,
/// and the seat on Brask: 400,000 km from the Lab, so every research order crosses the light delay
/// both ways, as every order does (ADR-009).
struct Lab
{
  GameLogic::Universe universe{ORDER_SEED, ORDER_STREAM};
  CommonLogic::SeatId seat;
  CommonLogic::PlaceId region;
  CommonLogic::PlaceId awayRegion;
  std::uint32_t home = 0;
  std::uint32_t materials = 0;
  SimTime now;

  /// _materialsUnits in the home stores; Command's reserve keeps 30 of them (D45).
  explicit Lab(std::int64_t _materialsUnits = 150)
  {
    const std::optional<CommonLogic::BodyId> halla = universe.System().FindBody("Halla");
    const std::optional<CommonLogic::BodyId> brask = universe.System().FindBody("Brask");
    if (!halla.has_value() || !brask.has_value())
    {
      throw std::logic_error("Arden has no Halla or no Brask.");
    }
    const std::optional<CommonLogic::SeatId> added = universe.AddSeat(ORDER_EMPIRE, *brask);
    region = universe.AddRegion(ORDER_EMPIRE, *halla);
    awayRegion = universe.AddRegion(ORDER_EMPIRE, *brask);
    materials = universe.AddPool(_materialsUnits * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
    const std::uint32_t propellant = universe.AddPool(60 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
    const bool assigned = universe.AssignPool(region, materials) && universe.AssignPool(region, propellant);
    const std::optional<GameLogic::SettlementId> cradle =
      universe.AddSettlement(ORDER_EMPIRE, *halla, region, CommonLogic::SettlementKind::Home, {});
    if (!added.has_value() || !assigned || !cradle.has_value())
    {
      throw std::logic_error("The seat, the stores or the settlement were refused.");
    }
    const std::optional<std::uint32_t> outpost =
      universe.AddOutpost({*cradle, 0, 5, GameLogic::ModuleLevels{3, 1, 1, 0, 1, 3, 0, 0, 0, 0}});
    if (!outpost.has_value())
    {
      throw std::logic_error("The outpost was refused.");
    }
    seat = *added;
    home = *outpost;
    Wait(SimDuration::Seconds(5));
  }

  void Wait(SimDuration _duration)
  {
    now = now + _duration;
    static_cast<void>(universe.AdvanceTo(now));
  }

  /// Sends the seat's research order, as the Lab's sheet would, to _recipient (the home region by
  /// default), and returns its id and the moments it was drafted with. Nothing is waited for.
  [[nodiscard]] std::pair<std::uint64_t, CommonLogic::OrderMoments> Send(CommonLogic::OrderKind _kind, ResearchItem _item,
                                                                         std::optional<CommonLogic::PlaceId> _recipient = std::nullopt)
  {
    CommonLogic::OrderRequest request;
    request.kind = _kind;
    request.recipient = _recipient.value_or(region);
    request.research = _item;
    const std::optional<std::uint64_t> order = universe.Submit(seat, request);
    if (!order.has_value())
    {
      throw std::logic_error("The order could not be drafted.");
    }
    return {*order, Record(*order).drafted};
  }

  /// Sends the order and waits until its result has reached the seat.
  const CommonLogic::OrderRecord& Answered(CommonLogic::OrderKind _kind, ResearchItem _item,
                                           std::optional<CommonLogic::PlaceId> _recipient = std::nullopt)
  {
    const auto [order, moments] = Send(_kind, _item, _recipient);
    now = moments.resultKnown + SimDuration::Milliseconds(1);
    static_cast<void>(universe.AdvanceTo(now));
    return Record(order);
  }

  [[nodiscard]] const CommonLogic::OrderRecord& Record(std::uint64_t _order) const
  {
    const CommonLogic::OrderRecord* record = universe.View(seat).FindOrder(_order);
    if (record == nullptr)
    {
      throw std::logic_error("The seat has no record of its order.");
    }
    return *record;
  }

  /// The Lab's queue as the empire holds it, the item under way first.
  [[nodiscard]] std::vector<ResearchItem> Queue() const
  {
    const GameLogic::Research* research = universe.ResearchOf(ORDER_EMPIRE);
    return research == nullptr ? std::vector<ResearchItem>{} : research->QueuedItems();
  }

  /// The Lab's queue as the seat last heard it.
  [[nodiscard]] std::vector<ResearchItem> HeardQueue() const
  {
    const CommonLogic::ResearchReading* reading = universe.View(seat).Research();
    return reading == nullptr ? std::vector<ResearchItem>{} : reading->report.QueuedItems();
  }
};

} // namespace

// Research orders from the seat (ADR-031, "research orders"): StartResearch and CancelResearch travel
// to the home region at light speed as every order does, the governor carries them out through the
// Lab's rules, and the Lab's queue comes back to the seat as a research report.
TEST_CLASS(ResearchOrderTests)
{
public:
  TEST_METHOD(AStartLandsAfterTheLightDelayAndTheSeatHearsTheQueue)
  {
    Lab lab;
    const std::int64_t before = lab.universe.PoolAmountTenths(lab.materials);
    const auto [order, moments] = lab.Send(CommonLogic::OrderKind::StartResearch, ResearchItem::SettlerShip);
    // It crosses 400,000 km: more than a second each way.
    Assert::IsTrue(moments.lands - lab.now > SimDuration::Seconds(1));
    Assert::IsTrue(moments.resultKnown - moments.lands > SimDuration::Seconds(1));

    // Until it lands, the Lab has nothing queued and nothing is paid.
    lab.now = moments.lands - SimDuration::Milliseconds(1);
    static_cast<void>(lab.universe.AdvanceTo(lab.now));
    Assert::IsTrue(lab.Queue().empty());
    Assert::AreEqual(before, lab.universe.PoolAmountTenths(lab.materials));

    // As it lands, the item is under way and paid; the seat does not know yet.
    lab.now = moments.lands;
    static_cast<void>(lab.universe.AdvanceTo(lab.now));
    Assert::IsTrue(lab.Queue() == std::vector<ResearchItem>{ResearchItem::SettlerShip});
    Assert::AreEqual(before - CommonLogic::ResearchCost(ResearchItem::SettlerShip).materialsTenths,
                     lab.universe.PoolAmountTenths(lab.materials));
    Assert::IsTrue(lab.HeardQueue().empty());

    // Its result and the Lab's report reach the seat after the delay back.
    lab.now = moments.resultKnown + SimDuration::Milliseconds(1);
    static_cast<void>(lab.universe.AdvanceTo(lab.now));
    const CommonLogic::OrderRecord& record = lab.Record(order);
    Assert::IsTrue(record.resultKnown.has_value());
    Assert::IsFalse(record.lapsed || record.researchRefusal.has_value());
    const CommonLogic::ResearchReading* reading = lab.universe.View(lab.seat).Research();
    Assert::IsNotNull(reading);
    const CommonLogic::ResearchReport heard = reading != nullptr ? reading->report : CommonLogic::ResearchReport{};
    Assert::AreEqual(lab.home, heard.outpost);
    Assert::AreEqual(std::size_t{1}, heard.queue.size());
    const CommonLogic::QueuedResearchReport underWay = heard.queue.empty() ? CommonLogic::QueuedResearchReport{} : heard.queue[0];
    Assert::IsTrue(underWay.item == ResearchItem::SettlerShip);
    Assert::IsTrue(underWay.done == moments.lands + CommonLogic::ResearchDuration(ResearchItem::SettlerShip));
    Assert::IsTrue(underWay.finishes == underWay.done.value_or(SimTime{}));
    Assert::IsTrue(underWay.refund == CommonLogic::ResearchRefund(ResearchItem::SettlerShip, true));

    // A second waits behind it, and finishes its own time after it.
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::Freighter));
    const CommonLogic::ResearchReading* both = lab.universe.View(lab.seat).Research();
    Assert::IsNotNull(both);
    const CommonLogic::ResearchReport two = both != nullptr ? both->report : CommonLogic::ResearchReport{};
    Assert::AreEqual(std::size_t{2}, two.queue.size());
    Assert::IsTrue(two.queue.size() == 2 && !two.queue[1].done.has_value() &&
                   two.queue[1].finishes == underWay.finishes + CommonLogic::ResearchDuration(ResearchItem::Freighter));

    // Researched, the item is in the seat's next report, and the one that waited is under way.
    lab.Wait(CommonLogic::ResearchDuration(ResearchItem::SettlerShip));
    const CommonLogic::ResearchReading* done = lab.universe.View(lab.seat).Research();
    Assert::IsNotNull(done);
    Assert::IsTrue(done != nullptr && done->report.researched[static_cast<std::size_t>(ResearchItem::SettlerShip)]);
    Assert::IsTrue(lab.HeardQueue() == std::vector<ResearchItem>{ResearchItem::Freighter});
  }

  TEST_METHOD(ACancelLandsAfterTheDelayAndGivesBackByD126)
  {
    Lab lab;
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::SettlerShip));
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::Freighter));
    const std::int64_t before = lab.universe.PoolAmountTenths(lab.materials);

    // The settler ship has the freighter waiting on it: its cancel lapses, and nothing changes.
    Assert::IsTrue(lab.Answered(CommonLogic::OrderKind::CancelResearch, ResearchItem::SettlerShip).lapsed);
    Assert::AreEqual(std::size_t{2}, lab.Queue().size());

    // The freighter waits: cancelled as it lands, it gives back all it cost.
    const auto [order, moments] = lab.Send(CommonLogic::OrderKind::CancelResearch, ResearchItem::Freighter);
    lab.now = moments.lands - SimDuration::Milliseconds(1);
    static_cast<void>(lab.universe.AdvanceTo(lab.now));
    Assert::AreEqual(std::size_t{2}, lab.Queue().size());
    lab.now = moments.resultKnown + SimDuration::Milliseconds(1);
    static_cast<void>(lab.universe.AdvanceTo(lab.now));
    Assert::IsFalse(lab.Record(order).lapsed);
    Assert::IsTrue(lab.Queue() == std::vector<ResearchItem>{ResearchItem::SettlerShip});
    Assert::IsTrue(lab.HeardQueue() == std::vector<ResearchItem>{ResearchItem::SettlerShip});
    Assert::AreEqual(before + CommonLogic::ResearchCost(ResearchItem::Freighter).materialsTenths,
                     lab.universe.PoolAmountTenths(lab.materials));

    // The settler ship is under way: it gives back half, and the Lab stands idle.
    const std::int64_t underWay = lab.universe.PoolAmountTenths(lab.materials);
    Assert::IsFalse(lab.Answered(CommonLogic::OrderKind::CancelResearch, ResearchItem::SettlerShip).lapsed);
    Assert::IsTrue(lab.Queue().empty() && lab.HeardQueue().empty());
    Assert::AreEqual(underWay + CommonLogic::ResearchRefund(ResearchItem::SettlerShip, true).materialsTenths,
                     lab.universe.PoolAmountTenths(lab.materials));

    // Nothing queued: a cancel lapses.
    Assert::IsTrue(lab.Answered(CommonLogic::OrderKind::CancelResearch, ResearchItem::SettlerShip).lapsed);
  }

  TEST_METHOD(ARefusedStartComesBackWithItsReason)
  {
    Lab lab;
    // Locked: the freighter needs the settler ship first.
    const CommonLogic::OrderRecord& locked = lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::Freighter);
    Assert::IsTrue(locked.lapsed && locked.researchRefusal == ResearchRefusal::EarlierNeeded);

    // The Lab busy: two in its queue, a third is refused.
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::SettlerShip));
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::GuardShip));
    Assert::IsTrue(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::DeepArray).researchRefusal ==
                   ResearchRefusal::QueueFull);
    Assert::IsTrue(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::GuardShip).researchRefusal ==
                   ResearchRefusal::AlreadyQueued);

    // No Lab in a region that does not hold the home outpost (D89).
    Assert::IsTrue(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::DeepArray, lab.awayRegion).researchRefusal ==
                   ResearchRefusal::NoLab);
    Assert::AreEqual(std::size_t{2}, lab.Queue().size());

    // Goods short: one material above the reserve, and nothing paid or queued.
    Lab poor(31);
    const std::int64_t held = poor.universe.PoolAmountTenths(poor.materials);
    Assert::IsTrue(held - poor.universe.PoolReserveTenths(poor.materials) <
                   CommonLogic::ResearchCost(ResearchItem::SettlerShip).materialsTenths);
    Assert::IsTrue(poor.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::SettlerShip).researchRefusal ==
                   ResearchRefusal::GoodsShort);
    Assert::IsTrue(poor.Queue().empty());
    Assert::AreEqual(held, poor.universe.PoolAmountTenths(poor.materials));
  }

  // The seat judges an item from its reports with the shared rules, and refuses what the server will
  // when the order lands, for every item, the stores aside (ADR-031, as ADR-034 asks of builds).
  TEST_METHOD(TheClientsResearchRulesAgreeWithTheServers)
  {
    Lab lab;
    const auto agree = [&lab]()
    {
      const CommonLogic::ResearchReading* reading = lab.universe.View(lab.seat).Research();
      const CommonLogic::OutpostReading* outpost = lab.universe.View(lab.seat).FindOutpost(lab.home);
      Assert::IsNotNull(outpost);
      const CommonLogic::ResearchReport heard = reading != nullptr ? reading->report : CommonLogic::ResearchReport{};
      const std::vector<ResearchItem> queued = heard.QueuedItems();
      const CommonLogic::ResearchState state{heard.researched, queued};
      const std::int32_t level = outpost != nullptr ? outpost->report.state.Level(CommonLogic::ModuleKind::Lab) : 0;
      for (std::uint8_t index = 0; index < CommonLogic::RESEARCH_ITEM_COUNT; ++index)
      {
        const auto item = static_cast<ResearchItem>(index);
        const auto code = [](std::optional<ResearchRefusal> _refusal)
        { return _refusal.has_value() && *_refusal != ResearchRefusal::GoodsShort ? static_cast<int>(*_refusal) : -1; };
        const std::wstring what = L"item " + std::to_wstring(index);
        Assert::AreEqual(code(lab.universe.ResearchRefusalFor(ORDER_EMPIRE, item)),
                         code(CommonLogic::ResearchRefusalFor(state, item, level)), what.c_str());
      }
    };
    agree();
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::SettlerShip));
    agree();
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::Freighter));
    agree();
    lab.Wait(CommonLogic::ResearchDuration(ResearchItem::SettlerShip) + SimDuration::Seconds(5));
    agree();
  }

  // Universe format 12, extended by research orders (ADR-006, ADR-031): an order in flight and the
  // seat's research reading survive a save. A save from before them, which has no readings at its end,
  // still loads; its seat hears the Lab's queue from its next order.
  TEST_METHOD(ResearchOrdersSurviveASaveAndASaveFromBeforeThemLoads)
  {
    Lab lab;
    static_cast<void>(lab.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::SettlerShip));
    const auto [order, moments] = lab.Send(CommonLogic::OrderKind::StartResearch, ResearchItem::GuardShip);
    const NeuronCore::SaveArchive written = lab.universe.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    GameLogic::Universe resumed = loaded.value_or(GameLogic::Universe{ORDER_SEED, ORDER_STREAM});
    Assert::IsTrue(resumed.Save().Bytes() == written.Bytes());
    const CommonLogic::OrderRecord* record = resumed.View(lab.seat).FindOrder(order);
    Assert::IsNotNull(record);
    Assert::IsTrue(record != nullptr && record->order.kind == CommonLogic::OrderKind::StartResearch &&
                   record->order.research == ResearchItem::GuardShip);
    // Read back, the seat's research is what its view saw.
    const CommonLogic::ResearchReading* seen = lab.universe.View(lab.seat).Research();
    const CommonLogic::ResearchReading* read = resumed.View(lab.seat).Research();
    Assert::IsTrue(seen != nullptr && read != nullptr);
    Assert::IsTrue(seen != nullptr && read != nullptr && read->report == seen->report && read->received == seen->received);
    Assert::IsTrue(read != nullptr && read->report.QueuedItems() == std::vector<ResearchItem>{ResearchItem::SettlerShip});
    static_cast<void>(resumed.AdvanceTo(moments.resultKnown + SimDuration::Milliseconds(1)));
    lab.now = moments.resultKnown + SimDuration::Milliseconds(1);
    static_cast<void>(lab.universe.AdvanceTo(lab.now));
    Assert::AreEqual(lab.universe.StateHash(), resumed.StateHash());

    // Without the readings at its end, it is a save from before research orders: it loads, with no
    // reading, and reads on as one.
    GameLogic::World world = lab.universe.Truth();
    NeuronCore::SaveArchive readings = NeuronCore::SaveArchive::ForWriting();
    world.SerializeResearchReadings(readings);
    std::vector<std::byte> before = lab.universe.Save().Bytes();
    before.resize(before.size() - readings.Bytes().size());
    auto oldReader = NeuronCore::SaveArchive::ForReading(before);
    std::optional<GameLogic::Universe> old = GameLogic::Universe::Load(oldReader);
    Assert::IsTrue(old.has_value());
    GameLogic::Universe restored = old.value_or(GameLogic::Universe{ORDER_SEED, ORDER_STREAM});
    Assert::IsNull(restored.View(lab.seat).Research());
    Assert::IsTrue(restored.ResearchOf(ORDER_EMPIRE) != nullptr &&
                   *restored.ResearchOf(ORDER_EMPIRE) == *lab.universe.ResearchOf(ORDER_EMPIRE));

    // A save as one was written before research orders, with nothing researched: it loads with an
    // empty research queue and no reading; the seat's first order then fills both.
    Lab fresh;
    GameLogic::World freshWorld = fresh.universe.Truth();
    NeuronCore::SaveArchive freshReadings = NeuronCore::SaveArchive::ForWriting();
    freshWorld.SerializeResearchReadings(freshReadings);
    std::vector<std::byte> older = fresh.universe.Save().Bytes();
    older.resize(older.size() - freshReadings.Bytes().size());
    auto olderReader = NeuronCore::SaveArchive::ForReading(older);
    std::optional<GameLogic::Universe> olderLoaded = GameLogic::Universe::Load(olderReader);
    Assert::IsTrue(olderLoaded.has_value());
    fresh.universe = olderLoaded.value_or(GameLogic::Universe{ORDER_SEED, ORDER_STREAM});
    Assert::IsNull(fresh.universe.View(fresh.seat).Research());
    Assert::IsTrue(fresh.Queue().empty());
    Assert::IsFalse(fresh.Answered(CommonLogic::OrderKind::StartResearch, ResearchItem::SettlerShip).lapsed);
    Assert::IsTrue(fresh.HeardQueue() == std::vector<ResearchItem>{ResearchItem::SettlerShip});
  }
};

} // namespace GameLogicTests
