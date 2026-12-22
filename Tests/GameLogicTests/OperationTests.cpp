#include "pch.h"

#include "Convoy.h"
#include "Flight.h"
#include "Ids.h"
#include "Operation.h"
#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "SimTime.h"
#include "Trip.h"
#include "Tuning.h"
#include "Universe.h"
#include "Vec2.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::Aim;
using CommonLogic::BodyId;
using CommonLogic::EndCondition;
using CommonLogic::ForceId;
using CommonLogic::OperationMoment;
using CommonLogic::OrderKind;
using CommonLogic::OrderRecord;
using CommonLogic::OrderRequest;
using CommonLogic::PlaceId;
using CommonLogic::SeatId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::OperationPhase;
using GameLogic::PLAYER_EMPIRE;
using GameLogic::RAIDER_EMPIRE;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 9;

constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId TUVE{2};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId VESPER_CUT{4};
constexpr BodyId ASHFALL{5};

// What a journey inside a group costs each point, in tenths: at 1 g, and at 0.3 g or less.
constexpr std::int64_t HARD_BURN_TENTHS_PER_POINT = 2;
constexpr std::int64_t LOW_BURN_TENTHS_PER_POINT = 1;

[[nodiscard]] OrderRequest OperationTo(PlaceId _recipient, Aim _aim, BodyId _target, EndCondition _end = EndCondition::Stay)
{
  OrderRequest request{OrderKind::Operation, _recipient};
  request.operation.aim = _aim;
  request.operation.target = _target;
  request.operation.end = _end;
  return request;
}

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
  CommonLogic::OperationPreview preview;
};

/// Sends _request from _seat now, after reading what it would be shown.
[[nodiscard]] Sent Send(GameLogic::Universe& _universe, SeatId _seat, const OrderRequest& _request)
{
  const std::optional<CommonLogic::OperationPreview> preview = _universe.PreviewOperation(_seat, _request);
  const std::optional<std::uint64_t> order = _universe.Submit(_seat, _request);
  if (!preview.has_value() || !order.has_value())
  {
    throw std::logic_error("The operation could not be sent.");
  }
  return {*order, *preview};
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

[[nodiscard]] const GameLogic::Operation& OperationFor(const GameLogic::Universe& _universe, std::uint64_t _order)
{
  for (const GameLogic::Operation& operation : _universe.Operations())
  {
    if (operation.OrderId() == _order)
    {
      return operation;
    }
  }
  throw std::logic_error("No operation carries the order.");
}

/// The moments the preview expects, in order.
[[nodiscard]] std::vector<OperationMoment> MomentsOf(const CommonLogic::OperationPreview& _preview)
{
  std::vector<OperationMoment> moments;
  moments.reserve(_preview.expected.size());
  for (const CommonLogic::Expectation& mark : _preview.expected)
  {
    moments.push_back(mark.moment);
  }
  return moments;
}

[[nodiscard]] SimTime LastDue(const CommonLogic::OperationPreview& _preview)
{
  SimTime last;
  for (const CommonLogic::Expectation& mark : _preview.expected)
  {
    last = std::max(last, mark.due);
  }
  return last;
}

/// Every mark the seat expected was filled at the moment it was due, and none with a failure.
void EveryMarkHeardWhenDue(const OrderRecord& _record)
{
  Assert::IsFalse(_record.expected.empty());
  for (const CommonLogic::Expectation& mark : _record.expected)
  {
    Assert::IsTrue(mark.heard == mark.due);
    Assert::IsFalse(mark.failed);
  }
  Assert::IsTrue(_record.NextExpected() == nullptr);
}

/// When _force's flight arrives.
[[nodiscard]] SimTime ArrivalOf(const GameLogic::Universe& _universe, ForceId _force)
{
  const std::optional<CommonLogic::Flight>& flight = _universe.Truth().ForceAt(_force).flight;
  if (!flight.has_value())
  {
    throw std::logic_error("The force is not flying.");
  }
  return flight->arrival;
}

/// How much less _pool holds in _universe than in _control, which had no operation.
[[nodiscard]] std::int64_t ChargedFrom(const GameLogic::Universe& _universe, const GameLogic::Universe& _control, std::uint32_t _pool)
{
  return _control.PoolAmountTenths(_pool) - _universe.PoolAmountTenths(_pool);
}

} // namespace

// MvpPlan S4.6, D40: an operation is sent once with its aim, its force and thrust, and one end
// condition. The seat expects word of each of its moments by a time it is shown before it sends,
// and its commander carries it through without hearing from the seat again.
TEST_CLASS(OperationTests)
{
public:
  // Reinforce, staying: the Home Squadron goes to Tuve and stays. Every mark is heard when it was
  // due, and the trip inside the group costs two tenths a point, once.
  TEST_METHOD(AReinforcementArrivesAndStays)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk control = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);

    const Sent sent = Send(universe, seat, OperationTo(desk.homeSquadronCommand, Aim::Reinforce, TUVE));
    Assert::IsTrue(MomentsOf(sent.preview) ==
                   std::vector<OperationMoment>{OperationMoment::Leaves, OperationMoment::TurnsRound, OperationMoment::Arrives});
    Assert::AreEqual(6 * HARD_BURN_TENTHS_PER_POINT, sent.preview.propellantTenths);

    const SimTime end = LastDue(sent.preview) + SimDuration::Hours(1);
    static_cast<void>(universe.AdvanceTo(end));
    static_cast<void>(control.universe.AdvanceTo(end));
    EveryMarkHeardWhenDue(RecordOf(universe, seat, sent.order));
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, end) == TUVE);
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::There);
    Assert::AreEqual(sent.preview.propellantTenths, ChargedFrom(universe, control.universe, desk.homePropellant));
  }

  // Return by a date: the squadron goes to Brask, waits there, and leaves as late as lets it be
  // back at Halla by the date. It pays for both legs as it leaves.
  TEST_METHOD(AnOperationReturnsByItsDate)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk control = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);

    OrderRequest request = OperationTo(desk.homeSquadronCommand, Aim::Reinforce, BRASK, EndCondition::ReturnByDate);
    request.operation.returnBy = universe.Now() + SimDuration::Days(1);
    const Sent sent = Send(universe, seat, request);
    Assert::IsTrue(sent.preview.expected.back().moment == OperationMoment::Returns);
    const SimTime back = sent.preview.expected.back().at;
    Assert::IsTrue(back <= request.operation.returnBy && back > request.operation.returnBy - SimDuration::Seconds(1));
    Assert::AreEqual(HARD_BURN_TENTHS_PER_POINT * 2 * 6, sent.preview.propellantTenths);

    static_cast<void>(universe.AdvanceTo(back - SimDuration::Hours(1)));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Returning);
    const SimTime end = request.operation.returnBy + SimDuration::Hours(1);
    static_cast<void>(universe.AdvanceTo(end));
    static_cast<void>(control.universe.AdvanceTo(end));
    EveryMarkHeardWhenDue(RecordOf(universe, seat, sent.order));
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, request.operation.returnBy) == HALLA);
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    Assert::AreEqual(sent.preview.propellantTenths, ChargedFrom(universe, control.universe, desk.homePropellant));
  }

  // Strike, returning after an engagement: the Vesper Guard strikes at a raider at Ashfall, which
  // refuses battle at those odds, and comes home: meeting it was the engagement, fought or not. The
  // return was not on the list; its word is added as it comes. The raider has a home elsewhere to
  // fall back to: one with nowhere to go is cornered, and would fight.
  TEST_METHOD(AStrikeReturnsAfterItsEngagement)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    const ForceId raider = universe.AddForce(RAIDER_EMPIRE, 1, ASHFALL);
    Assert::IsTrue(universe.SetHome(raider, HALLA));

    const Sent sent = Send(universe, seat, OperationTo(desk.vesperGuardCommand, Aim::Strike, ASHFALL, EndCondition::ReturnAfterEngagement));
    Assert::IsTrue(MomentsOf(sent.preview) == std::vector<OperationMoment>{OperationMoment::Leaves, OperationMoment::TurnsRound,
                                                                           OperationMoment::Arrives, OperationMoment::Acts});
    Assert::AreEqual(HARD_BURN_TENTHS_PER_POINT * 2 * 3, sent.preview.propellantTenths);

    const SimTime arrival = sent.preview.expected[2].at;
    static_cast<void>(universe.AdvanceTo(arrival));
    Assert::AreEqual(1, universe.Truth().ForceAt(raider).strengthPoints);
    Assert::IsTrue(OperationFor(universe, sent.order).Engaged());
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Returning);

    static_cast<void>(universe.AdvanceTo(arrival + SimDuration::Days(1)));
    const OrderRecord& record = RecordOf(universe, seat, sent.order);
    Assert::AreEqual(std::size_t{5}, record.expected.size());
    Assert::IsTrue(record.expected.back().moment == OperationMoment::Returns && record.expected.back().heard.has_value());
    Assert::IsTrue(record.NextExpected() == nullptr);
    Assert::IsTrue(universe.Truth().DockedAt(desk.vesperGuard, universe.Now()) == VESPER_WORKS);
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
  }

  // A sighting does not end an operation (D40): the guard at Vesper Cut, to return after an
  // engagement, watches a raider burn out of the very place it holds, and stays.
  TEST_METHOD(ASightingDoesNotEndAnOperation)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    const Sent sent =
      Send(universe, seat, OperationTo(desk.vesperGuardCommand, Aim::Reinforce, VESPER_CUT, EndCondition::ReturnAfterEngagement));
    static_cast<void>(universe.AdvanceTo(LastDue(sent.preview)));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::There);

    const std::optional<ForceId> raider =
      universe.AddForceInFlight(RAIDER_EMPIRE, 1, VESPER_CUT, ASHFALL, universe.Now(), CommonLogic::FlightProfile{1'000, std::nullopt});
    Assert::IsTrue(raider.has_value());
    const ForceId contact = raider.value_or(ForceId{});
    const SimTime raiderArrives = ArrivalOf(universe, contact);
    static_cast<void>(universe.AdvanceTo(raiderArrives + SimDuration::Hours(1)));

    Assert::IsTrue(universe.Truth().PlaceAt(desk.vesper).view.Find(contact) != nullptr);
    Assert::IsTrue(universe.View(seat).Find(contact) != nullptr);
    const GameLogic::Operation& operation = OperationFor(universe, sent.order);
    Assert::IsTrue(operation.Phase() == OperationPhase::There);
    Assert::IsFalse(operation.Engaged());
    Assert::IsTrue(universe.Truth().DockedAt(desk.vesperGuard, universe.Now()) == VESPER_CUT);
    Assert::AreEqual(std::size_t{3}, RecordOf(universe, seat, sent.order).expected.size());
  }

  // A report past its time is overdue: the guard, at any odds, strikes a raider of three times its
  // strength and is lost as it arrives. The turn was heard; the arrival is overdue from the
  // millisecond after it was due, with no word since the turn.
  TEST_METHOD(AReportPastItsTimeIsOverdue)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    static_cast<void>(universe.AddForce(RAIDER_EMPIRE, 10, ASHFALL));

    OrderRequest request = OperationTo(desk.vesperGuardCommand, Aim::Strike, ASHFALL);
    request.operation.odds = CommonLogic::AcceptedOdds::Any;
    const Sent sent = Send(universe, seat, request);
    const CommonLogic::Expectation turn = sent.preview.expected[1];
    const CommonLogic::Expectation arrives = sent.preview.expected[2];

    static_cast<void>(universe.AdvanceTo(arrives.due));
    Assert::AreEqual(0, universe.Truth().ForceAt(desk.vesperGuard).strengthPoints);
    const OrderRecord& record = RecordOf(universe, seat, sent.order);
    Assert::IsTrue(record.expected[1].heard == turn.due);
    Assert::IsFalse(record.OverdueAt(universe.Now()).has_value());

    static_cast<void>(universe.AdvanceTo(arrives.due + SimDuration::Milliseconds(1)));
    const std::optional<CommonLogic::Overdue> overdue = RecordOf(universe, seat, sent.order).OverdueAt(universe.Now());
    Assert::IsTrue(overdue.has_value());
    Assert::IsTrue(overdue.has_value() && overdue->moment == OperationMoment::Arrives && overdue->due == arrives.due);
    Assert::IsTrue(overdue.has_value() && overdue->noWordSince == turn.due);
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
  }

  // A force the engine takes says so: the guard, at its region's odds, strikes a raider of three
  // times its strength, refuses battle as it arrives and falls back. Its commander is alive, so
  // after the arrival and the engagement the seat hears that it could not stay, from where it is,
  // and nothing of it is left overdue.
  TEST_METHOD(AForceTheEngineTakesSaysSo)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    static_cast<void>(universe.AddForce(RAIDER_EMPIRE, 10, ASHFALL));

    const Sent sent = Send(universe, seat, OperationTo(desk.vesperGuardCommand, Aim::Strike, ASHFALL));
    const SimTime arrives = sent.preview.expected[2].due;
    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Hours(1)));

    Assert::IsTrue(universe.Truth().ForceAt(desk.vesperGuard).strengthPoints > 0);
    Assert::IsTrue(universe.Truth().DockedAt(desk.vesperGuard, universe.Now()) != ASHFALL);
    const OrderRecord& record = RecordOf(universe, seat, sent.order);
    Assert::IsFalse(record.expected.empty());
    const CommonLogic::Expectation& last = record.expected.back();
    Assert::IsTrue(last.moment == OperationMoment::Acts && last.heard.has_value() && last.failed);
    Assert::IsTrue(record.NextExpected() == nullptr);
    Assert::IsFalse(record.OverdueAt(universe.Now()).has_value());
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
  }

  // Scout: the guard passes Ashfall without braking, sees the raider there, and is back at Vesper
  // Works when its trip lands (D415). It always comes back, so it pays for both legs.
  TEST_METHOD(AScoutPassesItsTargetAndComesBack)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk control = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    const ForceId raider = universe.AddForce(RAIDER_EMPIRE, 2, ASHFALL);
    static_cast<void>(control.universe.AddForce(RAIDER_EMPIRE, 2, ASHFALL));

    const Sent sent = Send(universe, seat, OperationTo(desk.vesperGuardCommand, Aim::Scout, ASHFALL));
    Assert::IsTrue(MomentsOf(sent.preview) ==
                   std::vector<OperationMoment>{OperationMoment::Leaves, OperationMoment::Acts, OperationMoment::Returns});
    const SimTime left = sent.preview.expected[0].at;
    const std::optional<CommonLogic::Trip> trip =
      CommonLogic::PlanScoutTrip(universe.System(), VESPER_WORKS, ASHFALL, left, CommonLogic::MILLI_G_PER_G);
    Assert::IsTrue(trip.has_value() && sent.preview.expected[1].at == trip->passes && sent.preview.expected[2].at == trip->lands);
    Assert::AreEqual(HARD_BURN_TENTHS_PER_POINT * 2 * 3, sent.preview.propellantTenths);

    static_cast<void>(universe.AdvanceTo(sent.preview.expected[1].at));
    Assert::IsFalse(universe.Truth().DockedAt(desk.vesperGuard, universe.Now()).has_value());
    Assert::AreEqual(2, universe.Truth().ForceAt(raider).strengthPoints);

    const SimTime end = LastDue(sent.preview) + SimDuration::Hours(1);
    static_cast<void>(universe.AdvanceTo(end));
    static_cast<void>(control.universe.AdvanceTo(end));
    EveryMarkHeardWhenDue(RecordOf(universe, seat, sent.order));
    const CommonLogic::IdentificationReading* seen = universe.View(seat).FindIdentification(raider);
    Assert::IsTrue(seen != nullptr && seen->identification.strengthPoints == 2);
    Assert::IsTrue(universe.Truth().DockedAt(desk.vesperGuard, end) == VESPER_WORKS);
    Assert::AreEqual(sent.preview.propellantTenths, ChargedFrom(universe, control.universe, desk.vesperPropellant));
  }

  // A scout's trip (D415): it leaves on the course the preview planned, passes Ashfall where Ashfall is
  // at full speed, and is home when the trip lands, unseen and untouchable all the while: its truth
  // stays at Vesper Works, where no one meets it. The seat hears its course with its departure.
  TEST_METHOD(AScoutFliesItsTripOutAndHome)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    const Sent sent = Send(universe, seat, OperationTo(desk.vesperGuardCommand, Aim::Scout, ASHFALL));
    const SimTime left = sent.preview.expected[0].at;
    static_cast<void>(universe.AdvanceTo(left));

    const GameLogic::Force& guard = universe.Truth().ForceAt(desk.vesperGuard);
    Assert::IsTrue(guard.trip.has_value());
    const CommonLogic::Trip trip = guard.trip.value_or(CommonLogic::Trip{});
    Assert::IsTrue(trip.kind == CommonLogic::TripKind::Scout && trip.subject == ASHFALL.index && trip.home == VESPER_WORKS);
    Assert::IsTrue(trip.departure == left && trip.passes == sent.preview.expected[1].at && trip.lands == sent.preview.expected[2].at);
    Assert::IsTrue(guard.scoutingUntil == trip.lands);
    Assert::IsTrue(trip.OutboundAccelerationMetersPerSecondSquared() <= trip.HomeAccelerationMetersPerSecondSquared());
    const double passes = trip.passes.InSeconds();
    Assert::AreEqual(0.0, Distance(trip.PositionAt(universe.System(), passes), universe.System().BodyPositionAt(ASHFALL, passes)), 1.0);

    // Away, it is where it left for everyone else: not docked, in no one's way, and seen at its body.
    const SimTime middle = trip.TurnsForHome();
    static_cast<void>(universe.AdvanceTo(middle));
    Assert::IsFalse(universe.Truth().DockedAt(desk.vesperGuard, middle).has_value());
    Assert::IsTrue(universe.Truth().ForcesAt(VESPER_WORKS, universe.Truth().ForceAt(desk.vesperGuard).empire, middle).empty());
    Assert::AreEqual(0.0,
                     Distance(universe.Truth().ForcePositionAt(desk.vesperGuard, middle.InSeconds()),
                              universe.System().BodyPositionAt(VESPER_WORKS, middle.InSeconds())),
                     1e-6);
    const CommonLogic::ForceReading* heard = universe.View(seat).FindForce(desk.vesperGuard);
    Assert::IsTrue(heard != nullptr && heard->report.trip == trip);

    static_cast<void>(universe.AdvanceTo(trip.lands - SimDuration::Milliseconds(1)));
    Assert::IsFalse(universe.Truth().DockedAt(desk.vesperGuard, universe.Now()).has_value());
    static_cast<void>(universe.AdvanceTo(trip.lands));
    Assert::IsTrue(universe.Truth().DockedAt(desk.vesperGuard, trip.lands) == VESPER_WORKS);
    Assert::IsFalse(universe.Truth().ForceAt(desk.vesperGuard).trip.has_value());
  }

  // Found: Vesper's governor pays 40 materials, a founding ship flies from Vesper Works, and two
  // days after it arrives Ashfall is an outpost of Vesper that adds 2 propellant a day. Vesper holds
  // 40 materials at the start with a reserve of 20, and a founding is paid only from what is above
  // the reserve, so both runs are given 20 more first: the least that pays.
  TEST_METHOD(AFoundingBuildsAnOutpost)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk control = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    for (GameLogic::Universe* run : {&universe, &control.universe})
    {
      Assert::IsTrue(run->ScheduleDelivery(desk.vesperMaterials, run->Now(), 200));
      static_cast<void>(run->AdvanceTo(run->Now()));
    }
    const SeatId seat = SeatAt(universe, VESPER_WORKS);

    OrderRequest request = OperationTo(desk.vesper, Aim::Found, ASHFALL);
    request.operation.thrustMilliG = 300;
    const Sent sent = Send(universe, seat, request);
    Assert::IsTrue(MomentsOf(sent.preview) == std::vector<OperationMoment>{OperationMoment::Leaves, OperationMoment::TurnsRound,
                                                                           OperationMoment::Arrives, OperationMoment::Acts});
    Assert::IsTrue(sent.preview.expected[3].at == sent.preview.expected[2].at + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
    Assert::AreEqual(CommonLogic::FOUND_COST_MATERIALS * 10, sent.preview.materialsTenths);

    const SimTime founded = sent.preview.expected[3].at;
    static_cast<void>(universe.AdvanceTo(founded - SimDuration::Milliseconds(1)));
    Assert::IsFalse(universe.Truth().SettlementAtBody(ASHFALL).has_value());
    const std::int64_t rateBefore = universe.PoolRatePerDayTenths(desk.vesperPropellant);

    const SimTime end = LastDue(sent.preview) + SimDuration::Hours(1);
    static_cast<void>(universe.AdvanceTo(end));
    static_cast<void>(control.universe.AdvanceTo(end));
    EveryMarkHeardWhenDue(RecordOf(universe, seat, sent.order));
    const std::optional<GameLogic::SettlementId> outpost = universe.Truth().SettlementAtBody(ASHFALL);
    Assert::IsTrue(outpost.has_value());
    const GameLogic::Settlement& settlement = universe.Truth().SettlementAt(outpost.value_or(GameLogic::SettlementId{}));
    Assert::IsTrue(settlement.kind == CommonLogic::SettlementKind::Outpost && settlement.region == desk.vesper);
    Assert::AreEqual(CommonLogic::FOUNDED_OUTPOST_PROPELLANT_PER_DAY * 10,
                     universe.PoolRatePerDayTenths(desk.vesperPropellant) - rateBefore);
    Assert::AreEqual(sent.preview.materialsTenths, ChargedFrom(universe, control.universe, desk.vesperMaterials));
  }

  // Payments keep the reserve (the owner's answer of 5 December 2026). On day one Vesper holds 40
  // materials with a reserve of 20, and makes none, so a founding lapses as it lands and nothing is
  // paid. Home's spare freighter brings 30 materials to Vesper Works; once they land, the founding is
  // paid, down to 30, and Ashfall is built.
  TEST_METHOD(AFoundingAtVesperWaitsForMaterialsFromHome)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, VESPER_WORKS);
    const std::int64_t vesper = universe.PoolAmountTenths(desk.vesperMaterials);
    Assert::AreEqual(std::int64_t{400}, vesper);
    Assert::AreEqual(std::int64_t{200}, universe.PoolReserveTenths(desk.vesperMaterials));

    OrderRequest request = OperationTo(desk.vesper, Aim::Found, ASHFALL);
    request.operation.thrustMilliG = 300;
    const Sent refused = Send(universe, seat, request);
    static_cast<void>(universe.AdvanceTo(LastDue(refused.preview) + SimDuration::Hours(1)));
    Assert::IsTrue(RecordOf(universe, seat, refused.order).lapsed);
    Assert::IsFalse(universe.Truth().SettlementAtBody(ASHFALL).has_value());
    Assert::AreEqual(vesper, universe.PoolAmountTenths(desk.vesperMaterials));

    OrderRequest freighter{OrderKind::SendFreighter, desk.home};
    freighter.pool = desk.homeMaterials;
    freighter.site = VESPER_WORKS;
    const std::size_t convoys = universe.Convoys().size();
    Assert::IsTrue(universe.Submit(seat, freighter).has_value());
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));
    Assert::AreEqual(convoys + 1, universe.Convoys().size());
    const GameLogic::Convoy load = universe.Convoys().back();
    Assert::IsTrue(load.toPool == desk.vesperMaterials);
    Assert::AreEqual(CommonLogic::CONVOY_LOAD_UNITS * 10, load.cargoTenths);
    static_cast<void>(universe.AdvanceTo(load.arrival));
    const std::int64_t shippedIn = vesper + CommonLogic::CONVOY_LOAD_UNITS * 10;
    Assert::AreEqual(shippedIn, universe.PoolAmountTenths(desk.vesperMaterials));

    const Sent paid = Send(universe, seat, request);
    static_cast<void>(universe.AdvanceTo(LastDue(paid.preview) + SimDuration::Hours(1)));
    EveryMarkHeardWhenDue(RecordOf(universe, seat, paid.order));
    Assert::IsFalse(RecordOf(universe, seat, paid.order).lapsed);
    Assert::IsTrue(universe.Truth().SettlementAtBody(ASHFALL).has_value());
    Assert::AreEqual(shippedIn - CommonLogic::FOUND_COST_MATERIALS * 10, universe.PoolAmountTenths(desk.vesperMaterials));
  }

  // Escort: the escort waits at Halla for a convoy to Tuve, leaves with it on its profile, and
  // arrives with it.
  TEST_METHOD(AnEscortLeavesWithItsConvoy)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);
    GameLogic::Convoy convoy;
    convoy.empire = PLAYER_EMPIRE;
    convoy.from = HALLA;
    convoy.to = TUVE;
    convoy.fromPool = desk.homeMaterials;
    convoy.toPool = desk.homeMaterials;
    convoy.loadedTenths = 100;
    convoy.cargoTenths = 100;
    convoy.departure = universe.Now() + SimDuration::Hours(1);
    const std::optional<std::uint32_t> added = universe.AddConvoy(convoy);
    Assert::IsTrue(added.has_value());

    OrderRequest request = OperationTo(desk.escortCommand, Aim::Escort, TUVE);
    request.operation.convoy = added.value_or(0);
    const Sent sent = Send(universe, seat, request);
    Assert::IsTrue(sent.preview.expected[0].at == convoy.departure);
    Assert::AreEqual(2 * LOW_BURN_TENTHS_PER_POINT, sent.preview.propellantTenths);

    static_cast<void>(universe.AdvanceTo(convoy.departure - SimDuration::Milliseconds(1)));
    Assert::IsTrue(universe.Truth().DockedAt(desk.escort, universe.Now()) == HALLA);
    static_cast<void>(universe.AdvanceTo(convoy.departure));
    const GameLogic::Convoy& sailing = universe.Convoys()[added.value_or(0)];
    Assert::IsTrue(sailing.state == GameLogic::ConvoyState::InFlight);
    Assert::IsTrue(ArrivalOf(universe, desk.escort) == sailing.arrival);

    static_cast<void>(universe.AdvanceTo(LastDue(sent.preview) + SimDuration::Hours(1)));
    EveryMarkHeardWhenDue(RecordOf(universe, seat, sent.order));
    Assert::IsTrue(universe.Truth().DockedAt(desk.escort, universe.Now()) == TUVE);
  }

  // Move the seat: the order reaches the court ship at once, as the seat is aboard it. It is still
  // a day short of Vesper Works, so it leaves when it gets there, and takes the seat to Vesper Cut.
  TEST_METHOD(TheSeatMovesAboardTheCourtShip)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SimTime courtShipArrives = ArrivalOf(universe, desk.courtShip);

    const Sent sent = Send(universe, desk.seat, OperationTo(desk.courtShipCommand, Aim::MoveTheSeat, VESPER_CUT));
    Assert::IsTrue(sent.preview.expected[0].at == courtShipArrives);
    Assert::AreEqual(HARD_BURN_TENTHS_PER_POINT, sent.preview.propellantTenths);
    static_cast<void>(universe.AdvanceTo(courtShipArrives - SimDuration::Hours(1)));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Waiting);

    const SimTime end = LastDue(sent.preview) + SimDuration::Hours(1);
    static_cast<void>(universe.AdvanceTo(end));
    EveryMarkHeardWhenDue(RecordOf(universe, desk.seat, sent.order));
    Assert::IsTrue(universe.Truth().DockedAt(desk.courtShip, end) == VESPER_CUT);
    const PlaceId seatPlace = universe.Truth().SeatPlace(desk.seat);
    Assert::IsTrue(CommonLogic::Distance(universe.Truth().PlacePositionAt(seatPlace, end.InSeconds()),
                                         universe.System().BodyPositionAt(VESPER_CUT, end.InSeconds())) < 1.0);
  }

  // An operation whose store cannot pay for it does not leave: its first mark is filled with the
  // failure, and so is every one after it, so nothing is left waiting and nothing is overdue.
  TEST_METHOD(AnOperationTheStoreCannotPayForDoesNotLeave)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);
    Assert::IsTrue(universe.ScheduleDelivery(desk.homePropellant, universe.Now(), -universe.PoolAmountTenths(desk.homePropellant)));
    static_cast<void>(universe.AdvanceTo(universe.Now()));

    const Sent sent = Send(universe, seat, OperationTo(desk.homeSquadronCommand, Aim::Reinforce, TUVE));
    const SimTime end = LastDue(sent.preview) + SimDuration::Hours(1);
    static_cast<void>(universe.AdvanceTo(end));
    const OrderRecord& record = RecordOf(universe, seat, sent.order);
    Assert::IsTrue(
      std::ranges::all_of(record.expected, [](const CommonLogic::Expectation& _mark) { return _mark.failed && _mark.heard.has_value(); }));
    Assert::IsTrue(record.expected[0].heard == record.expected[0].due);
    Assert::IsFalse(record.OverdueAt(end).has_value());
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, end) == HALLA);
  }

  // An operation in flight is saved with its pending step, and a loaded run carries it through to
  // the same state as one that was never saved.
  TEST_METHOD(AnOperationUnderWaySurvivesASave)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SeatId seat = SeatAt(universe, HALLA);
    OrderRequest request = OperationTo(desk.homeSquadronCommand, Aim::Reinforce, BRASK, EndCondition::ReturnByDate);
    request.operation.returnBy = universe.Now() + SimDuration::Days(1);
    request.operation.odds = CommonLogic::AcceptedOdds::TwoToOne;
    const Sent sent = Send(universe, seat, request);
    static_cast<void>(universe.AdvanceTo(sent.preview.expected[1].at));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Outbound);

    const NeuronCore::SaveArchive written = universe.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    if (loaded.has_value())
    {
      Assert::AreEqual(universe.StateHash(), loaded->StateHash());
      const SimTime end = request.operation.returnBy + SimDuration::Hours(1);
      static_cast<void>(universe.AdvanceTo(end));
      static_cast<void>(loaded->AdvanceTo(end));
      Assert::AreEqual(universe.StateHash(), loaded->StateHash());
      Assert::IsTrue(OperationFor(*loaded, sent.order).Phase() == OperationPhase::Ended);
      EveryMarkHeardWhenDue(RecordOf(*loaded, seat, sent.order));
    }
  }
};

} // namespace GameLogicTests
