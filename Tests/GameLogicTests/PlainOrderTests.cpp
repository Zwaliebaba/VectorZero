#include "pch.h"

#include "Convoy.h"
#include "Flight.h"
#include "Ids.h"
#include "Order.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::OrderKind;
using CommonLogic::OrderMoments;
using CommonLogic::OrderRecord;
using CommonLogic::OrderRequest;
using CommonLogic::SeatId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::PLAYER_EMPIRE;
using GameLogic::RAIDER_EMPIRE;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 11;

constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId TUVE{2};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId PALE_HARBOR{6};

constexpr std::int64_t TENTHS = 10;

[[nodiscard]] SeatId SeatAt(GameLogic::Universe& _universe, BodyId _body)
{
  const std::optional<SeatId> seat = _universe.AddSeat(PLAYER_EMPIRE, _body);
  if (!seat.has_value())
  {
    throw std::logic_error("The seat could not be added.");
  }
  return *seat;
}

struct Sent
{
  std::uint64_t order = 0;
  OrderMoments drafted;
};

[[nodiscard]] Sent Send(GameLogic::Universe& _universe, SeatId _seat, const OrderRequest& _request)
{
  const std::optional<OrderMoments> drafted = _universe.Draft(_seat, _request);
  const std::optional<std::uint64_t> order = _universe.Submit(_seat, _request);
  if (!drafted.has_value() || !order.has_value())
  {
    throw std::logic_error("The order could not be sent.");
  }
  return {*order, *drafted};
}

[[nodiscard]] const OrderRecord& RecordOf(const GameLogic::Universe& _universe, SeatId _seat, std::uint64_t _order)
{
  const OrderRecord* record = _universe.View(_seat).FindOrder(_order);
  if (record == nullptr)
  {
    throw std::logic_error("The seat has no record of the order.");
  }
  return *record;
}

[[nodiscard]] OrderRequest Build(OrderKind _kind, CommonLogic::PlaceId _governor, BodyId _site)
{
  OrderRequest request{_kind, _governor};
  request.site = _site;
  return request;
}

/// Whether _sensor sees _force on its last sweep.
[[nodiscard]] bool Sees(const GameLogic::Universe& _universe, CommonLogic::SensorId _sensor, ForceId _force)
{
  return std::ranges::any_of(_universe.Truth().SensorAt(_sensor).inView,
                             [&](const GameLogic::Sighting& _sighting) { return _sighting.force == _force; });
}

} // namespace

// MvpPlan S4.6, section 12: the plain orders a governor carries out. Each is answered when it is
// done, or lapses when it cannot be.
TEST_CLASS(PlainOrderTests)
{
public:
  // Tuve's yard builds a point of strength for 20 materials in 3 days. The seat hears that it is
  // done when it said it would, and one yard builds one point at a time; Brask is not a yard. An
  // order that lapses is answered as it lands, so the seat knows it with the acknowledgement.
  TEST_METHOD(AYardBuildsAPointOfStrengthAtATime)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk control = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);

    const Sent build = Send(universe, seat, Build(OrderKind::BuildStrength, desk.home, TUVE));
    Assert::IsTrue(build.drafted.done == build.drafted.lands + SimDuration::Days(CommonLogic::BUILD_STRENGTH_DAYS));
    const Sent second = Send(universe, seat, Build(OrderKind::BuildStrength, desk.home, TUVE));
    const Sent atBrask = Send(universe, seat, Build(OrderKind::BuildStrength, desk.home, BRASK));
    static_cast<void>(universe.AdvanceTo(second.drafted.acknowledged));
    Assert::IsTrue(RecordOf(universe, seat, second.order).lapsed);
    static_cast<void>(universe.AdvanceTo(atBrask.drafted.acknowledged));
    Assert::IsTrue(RecordOf(universe, seat, atBrask.order).lapsed);

    static_cast<void>(universe.AdvanceTo(build.drafted.done - SimDuration::Milliseconds(1)));
    Assert::IsTrue(universe.Truth().ForcesAt(TUVE, PLAYER_EMPIRE, universe.Now()).empty());
    static_cast<void>(universe.AdvanceTo(build.drafted.resultKnown));
    static_cast<void>(control.universe.AdvanceTo(build.drafted.resultKnown));
    const OrderRecord& record = RecordOf(universe, seat, build.order);
    Assert::IsTrue(record.resultKnown == build.drafted.resultKnown && !record.lapsed);

    const std::vector<ForceId> built = universe.Truth().ForcesAt(TUVE, PLAYER_EMPIRE, universe.Now());
    Assert::AreEqual(std::size_t{1}, built.size());
    Assert::AreEqual(CommonLogic::BUILD_STRENGTH_POINTS, universe.Truth().ForceAt(built.front()).strengthPoints);
    Assert::IsTrue(universe.View(seat).FindForce(built.front()) != nullptr);
    Assert::AreEqual(CommonLogic::BUILD_STRENGTH_COST_MATERIALS * TENTHS,
                     control.universe.PoolAmountTenths(desk.homeMaterials) - universe.PoolAmountTenths(desk.homeMaterials));
  }

  // A build is paid only from what the store holds above its reserve (the owner's answer of
  // 5 December 2026). Home's reserve of materials is 70: at 89 a point of strength lapses and nothing
  // is paid, and at 90 it is paid down to the reserve and built.
  TEST_METHOD(ABuildIsNotPaidFromTheReserve)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk control = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const std::int64_t reserve = universe.PoolReserveTenths(desk.homeMaterials);
    Assert::AreEqual(std::int64_t{700}, reserve);
    const std::int64_t oneShort = reserve + CommonLogic::BUILD_STRENGTH_COST_MATERIALS * TENTHS - TENTHS;
    for (GameLogic::Universe* run : {&universe, &control.universe})
    {
      Assert::IsTrue(run->ScheduleDelivery(desk.homeMaterials, run->Now(), oneShort - run->PoolAmountTenths(desk.homeMaterials)));
      static_cast<void>(run->AdvanceTo(run->Now()));
    }
    const SeatId seat = SeatAt(universe, HALLA);

    const Sent refused = Send(universe, seat, Build(OrderKind::BuildStrength, desk.home, TUVE));
    static_cast<void>(universe.AdvanceTo(refused.drafted.acknowledged));
    Assert::IsTrue(RecordOf(universe, seat, refused.order).lapsed);
    static_cast<void>(control.universe.AdvanceTo(universe.Now()));
    Assert::AreEqual(control.universe.PoolAmountTenths(desk.homeMaterials), universe.PoolAmountTenths(desk.homeMaterials));

    for (GameLogic::Universe* run : {&universe, &control.universe})
    {
      Assert::IsTrue(run->ScheduleDelivery(desk.homeMaterials, run->Now(), TENTHS));
      static_cast<void>(run->AdvanceTo(run->Now()));
    }
    const Sent paid = Send(universe, seat, Build(OrderKind::BuildStrength, desk.home, TUVE));
    static_cast<void>(universe.AdvanceTo(paid.drafted.resultKnown));
    static_cast<void>(control.universe.AdvanceTo(paid.drafted.resultKnown));
    Assert::IsFalse(RecordOf(universe, seat, paid.order).lapsed);
    Assert::AreEqual(std::size_t{1}, universe.Truth().ForcesAt(TUVE, PLAYER_EMPIRE, universe.Now()).size());
    Assert::AreEqual(CommonLogic::BUILD_STRENGTH_COST_MATERIALS * TENTHS,
                     control.universe.PoolAmountTenths(desk.homeMaterials) - universe.PoolAmountTenths(desk.homeMaterials));
  }

  // A sensor built at Brask, for 30 materials in 2 days, sweeps from when it is done.
  TEST_METHOD(ASensorIsBuiltAtASettlement)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);
    const Sent build = Send(universe, seat, Build(OrderKind::BuildSensor, desk.home, BRASK));
    Assert::IsTrue(build.drafted.done == build.drafted.lands + SimDuration::Days(CommonLogic::BUILD_SENSOR_DAYS));

    static_cast<void>(universe.AdvanceTo(build.drafted.done - SimDuration::Milliseconds(1)));
    Assert::IsFalse(universe.Truth().SensorAt(BRASK, desk.home).has_value());
    static_cast<void>(universe.AdvanceTo(build.drafted.resultKnown));
    Assert::IsTrue(universe.Truth().SensorAt(BRASK, desk.home).has_value());
    Assert::IsTrue(RecordOf(universe, seat, build.order).resultKnown == build.drafted.resultKnown);

    // Halla has one already.
    const Sent again = Send(universe, seat, Build(OrderKind::BuildSensor, desk.home, HALLA));
    static_cast<void>(universe.AdvanceTo(again.drafted.acknowledged));
    Assert::IsTrue(RecordOf(universe, seat, again.order).lapsed);
  }

  // The Home array pointed at the Pale for a day sees twice as far that way: a raider braking at
  // low burn about one and a half astronomical units out is seen while it is pointed, and not
  // before or after, nor by a run that never pointed it.
  TEST_METHOD(ThePointedArraySeesTwiceAsFarForADay)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk control = GameLogic::MakeRulersDesk(SEED, STREAM);
    const CommonLogic::FlightProfile lowBurn{100, std::nullopt};
    const SimTime arrival = SimTime::Start() + SimDuration::Days(8);
    SimTime departure = arrival;
    for (int step = 0; step < 4; ++step)
    {
      const std::optional<CommonLogic::Flight> flight =
        CommonLogic::PlanFlight(desk.universe.System(), PALE_HARBOR, HALLA, departure, lowBurn);
      Assert::IsTrue(flight.has_value());
      departure = departure + (arrival - flight.value_or(CommonLogic::Flight{}).arrival);
    }
    const std::optional<ForceId> raider = desk.universe.AddForceInFlight(RAIDER_EMPIRE, 1, PALE_HARBOR, HALLA, departure, lowBurn);
    Assert::IsTrue(raider.has_value());
    static_cast<void>(control.universe.AddForceInFlight(RAIDER_EMPIRE, 1, PALE_HARBOR, HALLA, departure, lowBurn));
    const ForceId contact = raider.value_or(ForceId{});

    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);
    OrderRequest request{OrderKind::PointArray, desk.home};
    request.toward = desk.pale;
    const Sent pointed = Send(universe, seat, request);
    static_cast<void>(universe.AdvanceTo(pointed.drafted.lands - SimDuration::Milliseconds(1)));
    Assert::IsFalse(Sees(universe, desk.homeArray, contact));

    const SimTime looked = pointed.drafted.lands + SimDuration::Minutes(1);
    static_cast<void>(universe.AdvanceTo(looked));
    static_cast<void>(control.universe.AdvanceTo(looked));
    Assert::IsTrue(Sees(universe, desk.homeArray, contact));
    Assert::IsFalse(Sees(control.universe, desk.homeArray, contact));
    Assert::IsTrue(RecordOf(universe, seat, pointed.order).resultKnown.has_value());

    static_cast<void>(
      universe.AdvanceTo(pointed.drafted.lands + SimDuration::Hours(CommonLogic::POINTED_ARRAY_HOURS) + SimDuration::Minutes(1)));
    Assert::IsFalse(Sees(universe, desk.homeArray, contact));
  }

  // C-63: an order to point the array whose toward names the home's own region points it at the group of
  // the body it names, as it would at that group's region: a seat with no region but its home's names a
  // body. A body of the home's own group, or none, lapses, as its own region does.
  TEST_METHOD(TheArrayIsPointedAtTheGroupOfTheBodyItNames)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const CommonLogic::FlightProfile lowBurn{100, std::nullopt};
    const SimTime arrival = SimTime::Start() + SimDuration::Days(8);
    SimTime departure = arrival;
    for (int step = 0; step < 4; ++step)
    {
      const std::optional<CommonLogic::Flight> flight =
        CommonLogic::PlanFlight(desk.universe.System(), PALE_HARBOR, HALLA, departure, lowBurn);
      Assert::IsTrue(flight.has_value());
      departure = departure + (arrival - flight.value_or(CommonLogic::Flight{}).arrival);
    }
    const std::optional<ForceId> raider = desk.universe.AddForceInFlight(RAIDER_EMPIRE, 1, PALE_HARBOR, HALLA, departure, lowBurn);
    Assert::IsTrue(raider.has_value());
    const ForceId contact = raider.value_or(ForceId{});

    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);
    OrderRequest own{OrderKind::PointArray, desk.home};
    own.toward = desk.home;
    own.site = HALLA;
    const Sent atHome = Send(universe, seat, own);
    static_cast<void>(universe.AdvanceTo(atHome.drafted.lands + SimDuration::Minutes(1)));
    Assert::IsTrue(RecordOf(universe, seat, atHome.order).lapsed, L"Its own group is not pointed at");

    OrderRequest request{OrderKind::PointArray, desk.home};
    request.toward = desk.home;
    request.site = PALE_HARBOR;
    const Sent pointed = Send(universe, seat, request);
    static_cast<void>(universe.AdvanceTo(pointed.drafted.lands - SimDuration::Milliseconds(1)));
    Assert::IsFalse(Sees(universe, desk.homeArray, contact));
    static_cast<void>(universe.AdvanceTo(pointed.drafted.lands + SimDuration::Minutes(1)));
    Assert::IsTrue(Sees(universe, desk.homeArray, contact));
    Assert::IsFalse(RecordOf(universe, seat, pointed.order).lapsed);
  }

  // A convoy held in port by order stays there past its time, and leaves as soon as an order lets it
  // go.
  TEST_METHOD(AConvoyHeldInPortLeavesWhenItIsLetGo)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    GameLogic::Convoy convoy;
    convoy.empire = PLAYER_EMPIRE;
    convoy.from = VESPER_WORKS;
    convoy.to = HALLA;
    convoy.fromPool = desk.vesperPropellant;
    convoy.toPool = desk.homePropellant;
    convoy.loadedTenths = CommonLogic::CONVOY_LOAD_UNITS * TENTHS;
    convoy.cargoTenths = convoy.loadedTenths;
    convoy.departure = universe.Now() + SimDuration::Hours(2);
    const std::optional<std::uint32_t> added = universe.AddConvoy(convoy);
    Assert::IsTrue(added.has_value());
    const std::uint32_t index = added.value_or(0);

    OrderRequest hold{OrderKind::HoldConvoy, desk.vesper};
    hold.convoy = index;
    const Sent held = Send(universe, seat, hold);
    static_cast<void>(universe.AdvanceTo(convoy.departure + SimDuration::Hours(1)));
    Assert::IsTrue(universe.Convoys()[index].state == GameLogic::ConvoyState::Waiting);
    Assert::IsFalse(RecordOf(universe, seat, held.order).lapsed);

    hold.hold = false;
    const Sent released = Send(universe, seat, hold);
    static_cast<void>(universe.AdvanceTo(released.drafted.lands));
    Assert::IsTrue(universe.Convoys()[index].state == GameLogic::ConvoyState::InFlight);
    Assert::IsTrue(universe.Convoys()[index].departure == released.drafted.lands);
  }

  // Vesper's spare freighter carries a load of propellant to Halla at once; while it is away it
  // cannot be sent again.
  TEST_METHOD(TheSpareFreighterCarriesALoad)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    OrderRequest request{OrderKind::SendFreighter, desk.vesper};
    request.pool = desk.vesperPropellant;
    request.site = HALLA;
    const std::size_t before = universe.Convoys().size();
    const Sent sent = Send(universe, seat, request);
    const Sent again = Send(universe, seat, request);
    static_cast<void>(universe.AdvanceTo(again.drafted.resultKnown));

    Assert::AreEqual(before + 1, universe.Convoys().size());
    const GameLogic::Convoy& run = universe.Convoys().back();
    Assert::IsTrue(run.state == GameLogic::ConvoyState::InFlight && run.spareOf == desk.vesper);
    Assert::IsTrue(run.departure == sent.drafted.lands && run.toPool == desk.homePropellant);
    Assert::AreEqual(CommonLogic::CONVOY_LOAD_UNITS * TENTHS, run.cargoTenths);
    Assert::IsFalse(RecordOf(universe, seat, sent.order).lapsed);
    Assert::IsTrue(RecordOf(universe, seat, again.order).lapsed);
  }
};

} // namespace GameLogicTests
