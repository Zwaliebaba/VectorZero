#include "pch.h"

#include "Order.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Universe.h"

#include <cstdint>
#include <optional>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::OrderKind;
using CommonLogic::OrderMoments;
using CommonLogic::OrderRequest;
using CommonLogic::PlaceId;
using CommonLogic::SeatId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::PLAYER_EMPIRE;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261204;
constexpr std::uint64_t STREAM = 5;

constexpr BodyId HALLA{0};

[[nodiscard]] OrderMoments DraftOf(const GameLogic::Universe& _universe, SeatId _seat, PlaceId _recipient)
{
  const std::optional<OrderMoments> moments = _universe.Draft(_seat, OrderRequest{OrderKind::AskForDetail, _recipient});
  if (!moments.has_value())
  {
    throw std::logic_error("The order could not be drafted.");
  }
  return *moments;
}

[[nodiscard]] std::uint64_t SubmitTo(GameLogic::Universe& _universe, SeatId _seat, PlaceId _recipient)
{
  const std::optional<std::uint64_t> order = _universe.Submit(_seat, OrderRequest{OrderKind::AskForDetail, _recipient});
  if (!order.has_value())
  {
    throw std::logic_error("The order could not be sent.");
  }
  return *order;
}

[[nodiscard]] const CommonLogic::OrderRecord& RecordOf(const GameLogic::Universe& _universe, SeatId _seat, std::uint64_t _order)
{
  const CommonLogic::OrderRecord* record = _universe.View(_seat).FindOrder(_order);
  if (record == nullptr)
  {
    throw std::logic_error("The seat has no record of the order.");
  }
  return *record;
}

/// The one-way delay from the seat to _recipient now: when an order sent now would land.
[[nodiscard]] double MinutesToLand(const GameLogic::Universe& _universe, SeatId _seat, PlaceId _recipient)
{
  return (DraftOf(_universe, _seat, _recipient).lands - _universe.Now()).InSeconds() / 60.0;
}

/// Whether every moment the seat has heard is the moment it was drafted with.
void HeardAsDrafted(const CommonLogic::OrderRecord& _record)
{
  Assert::IsTrue(_record.acknowledged.has_value() && _record.resultKnown.has_value());
  Assert::IsTrue(_record.acknowledged.value_or(SimTime{}) == _record.drafted.acknowledged);
  Assert::IsTrue(_record.resultKnown.value_or(SimTime{}) == _record.drafted.resultKnown);
}

} // namespace

// MvpPlan S3.5: an order travels, is carried out on arrival and acknowledged, and its four moments
// are known before it is sent.
TEST_CLASS(OrderTests)
{
public:
  // The Pale is five light-hours from Halla: an answer is known ten hours after the question is
  // sent, plus the time to carry it out.
  TEST_METHOD(AnOrderToThePaleIsAnsweredTenHoursAfterItIsSent)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const std::optional<SeatId> atHalla = universe.AddSeat(PLAYER_EMPIRE, HALLA);
    Assert::IsTrue(atHalla.has_value());
    const SeatId seat = atHalla.value_or(SeatId{});
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(2)));

    const SimTime sent = universe.Now();
    const OrderMoments drafted = DraftOf(universe, seat, desk.pale);
    Assert::IsFalse(drafted.estimated);
    const SimDuration carryOut = CommonLogic::CarryOutDuration(OrderKind::AskForDetail);
    Assert::IsTrue(drafted.done == drafted.lands + carryOut);
    Assert::AreEqual(10.0, (drafted.resultKnown - sent - carryOut).InHours(), 0.1);
    Assert::IsTrue(drafted.acknowledged <= drafted.resultKnown);

    const std::uint64_t order = SubmitTo(universe, seat, desk.pale);
    Assert::IsTrue(RecordOf(universe, seat, order).drafted.resultKnown == drafted.resultKnown);

    static_cast<void>(universe.AdvanceTo(drafted.resultKnown - SimDuration::Milliseconds(1)));
    Assert::IsFalse(RecordOf(universe, seat, order).resultKnown.has_value());
    static_cast<void>(universe.AdvanceTo(drafted.resultKnown));
    HeardAsDrafted(RecordOf(universe, seat, order));

    // The answer: the Pale Guard at Pale Harbor, and the Pale's two stores, as they were when it was
    // done.
    const CommonLogic::ForceReading* paleGuard = universe.View(seat).FindForce(desk.paleGuard);
    Assert::IsTrue(paleGuard != nullptr);
    Assert::IsTrue(paleGuard->asOf == drafted.done);
    Assert::AreEqual(2, paleGuard->report.strengthPoints);
    Assert::AreEqual(std::size_t{2}, universe.View(seat).Pools().size());
    Assert::AreEqual(desk.paleMaterials, universe.View(seat).Pools()[0].report.pool);
    Assert::AreEqual(std::int64_t{300}, universe.View(seat).Pools()[0].report.amountTenths);
  }

  // A force in flight is where the seat believes its plan has taken it, so its moments are
  // estimates. R-1 has had no other order, so they come true to the millisecond.
  TEST_METHOD(AnOrderToAForceInFlightGivesItsMomentsAsEstimates)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const OrderMoments drafted = DraftOf(universe, desk.seat, desk.reliefCommand);
    Assert::IsTrue(drafted.estimated);
    Assert::IsFalse(DraftOf(universe, desk.seat, desk.vesper).estimated);

    const std::uint64_t order = SubmitTo(universe, desk.seat, desk.reliefCommand);
    static_cast<void>(universe.AdvanceTo(drafted.resultKnown));
    HeardAsDrafted(RecordOf(universe, desk.seat, order));

    const CommonLogic::ForceReading* relief = universe.View(desk.seat).FindForce(desk.relief);
    Assert::IsTrue(relief != nullptr && relief->asOf == drafted.done && relief->report.flight.has_value());
  }

  TEST_METHOD(AnOrderGoesOnlyToAGovernorOrACommanderOfTheSeatsEmpire)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const PlaceId seatPlace = universe.Truth().SeatPlace(desk.seat);
    const PlaceId raiders = universe.AddRegion(GameLogic::RAIDER_EMPIRE, BodyId{5});
    Assert::IsFalse(universe.Draft(desk.seat, OrderRequest{OrderKind::AskForDetail, seatPlace}).has_value());
    Assert::IsFalse(universe.Draft(desk.seat, OrderRequest{OrderKind::AskForDetail, raiders}).has_value());
    Assert::IsFalse(universe.Draft(desk.seat, OrderRequest{OrderKind::AskForDetail, PlaceId{999}}).has_value());
    Assert::IsFalse(universe.Submit(desk.seat, OrderRequest{OrderKind::AskForDetail, raiders}).has_value());
    Assert::AreEqual(std::size_t{0}, universe.View(desk.seat).Orders().size());
  }

  // MvpPlan S3.7: the seat aboard the court ship, in the last day of its flight to Vesper. The delay
  // to Vesper falls from 2 minutes to seconds, the delay to Home rises from 18 minutes to 20, and
  // orders sent on the way are acknowledged and answered at the moments drafted for them.
  TEST_METHOD(TheDelaysChangeAsTheSeatFlies)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;

    Assert::AreEqual(2.0, MinutesToLand(universe, desk.seat, desk.vesper), 0.1);
    Assert::AreEqual(18.0, MinutesToLand(universe, desk.seat, desk.home), 1.0);
    const std::uint64_t earlyToVesper = SubmitTo(universe, desk.seat, desk.vesper);
    const std::uint64_t earlyToHome = SubmitTo(universe, desk.seat, desk.home);

    double toVesper = MinutesToLand(universe, desk.seat, desk.vesper);
    double toHome = MinutesToLand(universe, desk.seat, desk.home);
    for (int hour = 1; hour <= 23; ++hour)
    {
      static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(hour)));
      const double nextToVesper = MinutesToLand(universe, desk.seat, desk.vesper);
      const double nextToHome = MinutesToLand(universe, desk.seat, desk.home);
      Assert::IsTrue(nextToVesper < toVesper && nextToHome > toHome);
      toVesper = nextToVesper;
      toHome = nextToHome;
    }
    Assert::IsTrue(toVesper * 60.0 < 1.0); // an hour out it is under a light-second away
    Assert::AreEqual(20.0, toHome, 1.0);

    const std::uint64_t lateToVesper = SubmitTo(universe, desk.seat, desk.vesper);
    const std::uint64_t lateToHome = SubmitTo(universe, desk.seat, desk.home);
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(25)));
    for (const std::uint64_t order : {earlyToVesper, earlyToHome, lateToVesper, lateToHome})
    {
      HeardAsDrafted(RecordOf(universe, desk.seat, order));
    }
  }

  // An order and its answers on their way survive a save, and land as they would have.
  TEST_METHOD(OrdersOnTheirWaySurviveASave)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& straight = desk.universe;
    const auto origin = straight.Truth().PlacePositionAt(straight.Truth().SeatPlace(desk.seat), straight.Now().InSeconds());
    const std::uint64_t order = SubmitTo(straight, desk.seat, desk.pale);
    const auto path = RecordOf(straight, desk.seat, order).drafted.path;
    Assert::IsTrue(path.has_value());
    if (!path.has_value())
    {
      throw std::logic_error("An order needs its transmission geometry.");
    }
    Assert::IsTrue(path->sentFromMeters == origin);
    const auto arrival = RecordOf(straight, desk.seat, order).drafted.lands;
    Assert::IsTrue(path->landsAtMeters == straight.Truth().PlacePositionAt(desk.pale, arrival.InSeconds()));
    static_cast<void>(straight.AdvanceTo(SimTime::Start() + SimDuration::Hours(6)));
    const auto advanced = RecordOf(straight, desk.seat, order).drafted.path;
    Assert::IsTrue(advanced.has_value());
    if (!advanced.has_value())
    {
      throw std::logic_error("An in-flight order lost its transmission geometry.");
    }
    Assert::IsTrue(advanced->sentFromMeters == origin);

    NeuronCore::SaveArchive written = straight.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    if (!loaded.has_value())
    {
      return;
    }

    const auto restored = RecordOf(*loaded, desk.seat, order).drafted.path;
    Assert::IsTrue(restored.has_value());
    if (!restored.has_value())
    {
      throw std::logic_error("The restored order needs its transmission geometry.");
    }
    Assert::IsTrue(restored->sentFromMeters == origin && restored->landsAtMeters == path->landsAtMeters &&
                   restored->confirmationAtMeters == path->confirmationAtMeters);

    const SimTime end = SimTime::Start() + SimDuration::Hours(12);
    static_cast<void>(straight.AdvanceTo(end));
    static_cast<void>(loaded->AdvanceTo(end));
    Assert::AreEqual(straight.StateHash(), loaded->StateHash());
    HeardAsDrafted(RecordOf(*loaded, desk.seat, order));
  }
};

} // namespace GameLogicTests
