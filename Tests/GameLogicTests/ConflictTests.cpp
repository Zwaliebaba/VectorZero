#include "pch.h"

#include "Fight.h"
#include "Flight.h"
#include "Governor.h"
#include "Random.h"
#include "ResponseBudget.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::PlaceId;
using CommonLogic::ResponseLine;
using CommonLogic::SettlementKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::PLAYER_EMPIRE;
using GameLogic::RAIDER_EMPIRE;
using GameLogic::SettlementId;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261204;
constexpr std::uint64_t STREAM = 4;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId ASHFALL{5};
constexpr BodyId PALE_HARBOR{6};
constexpr BodyId FARPOINT{7};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

/// A raider of _points that leaves _from, its home, so as to reach _to at about _arrival: to the
/// millisecond inside a group, and within the drift of the orbits between groups.
[[nodiscard]] ForceId RaiderArriving(GameLogic::Universe& _universe, std::int32_t _points, BodyId _from, BodyId _to, SimTime _arrival)
{
  const std::optional<CommonLogic::Flight> planned = CommonLogic::PlanFlight(_universe.System(), _from, _to, SimTime::Start(), ONE_G);
  if (!planned.has_value())
  {
    throw std::logic_error("A raider's flight could not be planned.");
  }
  const SimTime departure = _arrival - (planned->arrival - SimTime::Start());
  const std::optional<ForceId> raider = _universe.AddForceInFlight(RAIDER_EMPIRE, _points, _from, _to, departure, ONE_G);
  if (!raider.has_value() || !_universe.SetHome(*raider, _from))
  {
    throw std::logic_error("A raider could not be placed.");
  }
  return *raider;
}

[[nodiscard]] SimTime ArrivalOf(const GameLogic::Universe& _universe, ForceId _force)
{
  const std::optional<CommonLogic::Flight>& flight = _universe.Truth().ForceAt(_force).flight;
  if (!flight.has_value())
  {
    throw std::logic_error("The force is not in flight.");
  }
  return flight->arrival;
}

[[nodiscard]] std::optional<BodyId> DestinationOf(const GameLogic::World& _world, ForceId _force)
{
  return _world.ForceAt(_force).flight.transform([](const CommonLogic::Flight& _flight) { return _flight.to; });
}

[[nodiscard]] SettlementId Settle(GameLogic::Universe& _universe, BodyId _body, PlaceId _region, SettlementKind _kind)
{
  const std::optional<SettlementId> settlement = _universe.AddSettlement(PLAYER_EMPIRE, _body, _region, _kind, {});
  if (!settlement.has_value())
  {
    throw std::logic_error("A settlement could not be placed.");
  }
  return *settlement;
}

/// The Pale with no one in it: a region at Pale Harbor, the two settlements, and the raiders hostile.
struct EmptyPale
{
  GameLogic::Universe universe{SEED, STREAM};
  PlaceId region{};
  SettlementId paleHarbor{};
  SettlementId farpoint{};

  EmptyPale()
  {
    region = universe.AddRegion(PLAYER_EMPIRE, PALE_HARBOR);
    paleHarbor = Settle(universe, PALE_HARBOR, region, SettlementKind::Developed);
    farpoint = Settle(universe, FARPOINT, region, SettlementKind::Outpost);
    universe.SetHostile(PLAYER_EMPIRE, RAIDER_EMPIRE);
  }
};

[[nodiscard]] double Minutes(SimDuration _duration)
{
  return _duration.InSeconds() / 60.0;
}

} // namespace

// MvpPlan S4.1: a region's stores, and each settlement's share of their rates.
TEST_CLASS(RegionTests)
{
public:
  // Section 12: Halla uses 3 and Tuve 1 a day, and Home makes none.
  // Home's propellant, 50 at 4 a day, would last twelve and a half days. Running low raises supply
  // low, and with no standing answer Home rations at act-by (section 13): from then it uses half, and
  // runs dry when the half rate says, not on day 12.
  TEST_METHOD(HomesPropellantLastsUntilTheHalfRateRunsItDryOnceHomeRations)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::AreEqual(std::int64_t{-40}, universe.PoolRatePerDayTenths(desk.homePropellant));

    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(3)));
    const GameLogic::Governor* home = universe.GovernorOf(desk.home);
    Assert::IsTrue(home != nullptr);
    const CommonLogic::Situation* low = home->FindOpen({CommonLogic::SituationKind::SupplyLow, desk.homePropellant});
    Assert::IsTrue(low != nullptr && low->actBy.has_value());
    const SimTime actBy = low->actBy.value_or(SimTime::Start());

    static_cast<void>(universe.AdvanceTo(actBy - SimDuration::Milliseconds(1)));
    Assert::AreEqual(std::int64_t{-40}, universe.PoolRatePerDayTenths(desk.homePropellant));
    static_cast<void>(universe.AdvanceTo(actBy));
    Assert::IsTrue(home->IsRationing());
    Assert::AreEqual(std::int64_t{-20}, universe.PoolRatePerDayTenths(desk.homePropellant));

    const std::int64_t left = universe.PoolAmountTenths(desk.homePropellant);
    const SimTime dry = actBy + SimDuration::Milliseconds(left * SimDuration::Days(1).InMilliseconds() / 20);
    Assert::IsTrue(dry > SimTime::Start() + SimDuration::Days(12) + SimDuration::Hours(12));
    // Within the 72 minutes a tenth lasts at the half rate, either side.
    static_cast<void>(universe.AdvanceTo(dry - SimDuration::Hours(2)));
    Assert::IsFalse(universe.IsPoolEmpty(desk.homePropellant));
    static_cast<void>(universe.AdvanceTo(dry + SimDuration::Hours(2)));
    Assert::IsTrue(universe.IsPoolEmpty(desk.homePropellant));
  }

  // 50 at 4 a day falls under 10 days' worth, 40, after two and a half days.
  TEST_METHOD(TheSupplyAlarmFiresUnderTenDays)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(2) + SimDuration::Hours(12)));
    Assert::IsFalse(universe.IsPoolLow(desk.homePropellant));
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(2) + SimDuration::Hours(13)));
    Assert::IsTrue(universe.IsPoolLow(desk.homePropellant));
    Assert::IsFalse(universe.IsPoolLow(desk.vesperPropellant));
  }

  // Farpoint falls to raiders: its 5 a day stops for 7 days, and the Pale's two stores lose half of
  // what they hold above the reserve. Pale Harbor stands to while the raiders are within a day of it,
  // so what the sack stops is read as the change it makes.
  TEST_METHOD(ASackedSettlementsShareStopsForSevenDays)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const SimTime falls = ArrivalOf(universe, raider) + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS);
    Assert::AreEqual(std::int64_t{80}, universe.PoolRatePerDayTenths(desk.palePropellant));

    static_cast<void>(universe.AdvanceTo(falls - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolRatePerDayTenths(desk.palePropellant);
    static_cast<void>(universe.AdvanceTo(falls));
    Assert::AreEqual(before - 50, universe.PoolRatePerDayTenths(desk.palePropellant));
    Assert::IsTrue(universe.Truth().SettlementAt(desk.farpoint).OutputStoppedAt(falls));

    const GameLogic::Force& loaded = universe.Truth().ForceAt(raider);
    Assert::AreEqual(std::int64_t{75}, loaded.cargoMaterialsTenths);
    Assert::AreEqual(std::int64_t{225}, universe.PoolAmountTenths(desk.paleMaterials));
    const std::int64_t taken = loaded.cargoPropellantTenths;
    const std::int64_t left = universe.PoolAmountTenths(desk.palePropellant);
    Assert::IsTrue(taken > 0);
    Assert::AreEqual((left + taken - universe.PoolReserveTenths(desk.palePropellant)) / 2, taken);

    // Then they go home, and output resumes 7 days on.
    Assert::IsFalse(universe.Truth().DockedAt(raider, falls).has_value());
    const SimTime resumes = falls + SimDuration::Days(CommonLogic::SACK_OUTPUT_STOP_DAYS);
    static_cast<void>(universe.AdvanceTo(resumes - SimDuration::Milliseconds(1)));
    Assert::AreEqual(std::int64_t{30}, universe.PoolRatePerDayTenths(desk.palePropellant)); // the raiders have gone
    static_cast<void>(universe.AdvanceTo(resumes));
    Assert::AreEqual(std::int64_t{80}, universe.PoolRatePerDayTenths(desk.palePropellant));
  }

  // What a sack stops is what the settlement makes; what it uses goes on. Home's reserve stays, so
  // that Tuve falls.
  TEST_METHOD(ASackedSettlementGoesOnUsingWhatItUses)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine stay;
    stay.Stand(CommonLogic::Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.home, stay));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, BodyId{2}, SimTime::Start() + SimDuration::Days(5));
    const SimTime falls = ArrivalOf(universe, raider) + SimDuration::Hours(CommonLogic::DEVELOPED_SIEGE_CLOCK_HOURS);
    static_cast<void>(universe.AdvanceTo(falls - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolRatePerDayTenths(desk.homePropellant);
    static_cast<void>(universe.AdvanceTo(falls));
    Assert::IsTrue(universe.Truth().SettlementAt(desk.tuve).OutputStoppedAt(falls));
    Assert::AreEqual(before, universe.PoolRatePerDayTenths(desk.homePropellant));
  }
};

// MvpPlan S4.2: the fight of section 13 at a place. Each case of the fight itself is held in
// CommonLogicTests; these hold how the world brings sides together.
TEST_CLASS(EngagementTests)
{
public:
  // Two forces of 2 at Brask meet a raider of 3 as one force of 4.
  TEST_METHOD(ForcesInOnePlaceFightAsOne)
  {
    GameLogic::Universe universe(SEED, STREAM);
    static_cast<void>(universe.AddRegion(PLAYER_EMPIRE, HALLA));
    universe.SetHostile(PLAYER_EMPIRE, RAIDER_EMPIRE);
    const ForceId first = universe.AddForce(PLAYER_EMPIRE, 2, BRASK);
    const ForceId second = universe.AddForce(PLAYER_EMPIRE, 2, BRASK);
    const ForceId raider = universe.AddForce(RAIDER_EMPIRE, 3, HALLA);
    Assert::IsTrue(universe.SetHome(raider, ASHFALL));
    Assert::IsTrue(universe.Dispatch(raider, BRASK, ONE_G));
    const SimTime arrives = ArrivalOf(universe, raider);
    static_cast<void>(universe.AdvanceTo(arrives));

    // Nothing else in this world draws on the generator, so the die is its first throw.
    NeuronCore::Random random(SEED, STREAM);
    const std::int32_t die = CommonLogic::ThrowDie(random);
    const CommonLogic::FightResult expected = CommonLogic::Fight({4, false, true}, {3, false, false}, die);
    const GameLogic::World& world = universe.Truth();
    Assert::AreEqual(expected.firstLeft, world.ForceAt(first).strengthPoints + world.ForceAt(second).strengthPoints);
    Assert::AreEqual(expected.secondLeft, world.ForceAt(raider).strengthPoints);
    Assert::IsTrue(expected.firstHolds);
    Assert::IsTrue(world.DockedAt(second, arrives) == BRASK);     // losses fall on the side's forces in the order of their ids
    Assert::IsFalse(world.DockedAt(raider, arrives).has_value()); // fallen back towards home, or destroyed
  }

  // A raider of 2 finds a guard of 3, which counts 4 dug in: at one and a half to one it does not
  // fight, and goes home whole. Without the dug-in point it would have fought.
  TEST_METHOD(ANewcomerAtWorseThanItsOddsWithdrawsWhole)
  {
    EmptyPale pale;
    GameLogic::Universe& universe = pale.universe;
    const ForceId guard = universe.AddForce(PLAYER_EMPIRE, 3, PALE_HARBOR);
    const ForceId raider = RaiderArriving(universe, 2, FARPOINT, PALE_HARBOR, SimTime::Start() + SimDuration::Hours(4));
    const SimTime arrives = ArrivalOf(universe, raider);
    static_cast<void>(universe.AdvanceTo(arrives));

    const GameLogic::World& world = universe.Truth();
    Assert::AreEqual(3, world.ForceAt(guard).strengthPoints);
    Assert::AreEqual(2, world.ForceAt(raider).strengthPoints);
    Assert::IsTrue(DestinationOf(world, raider) == FARPOINT);
    Assert::IsFalse(world.SettlementAt(pale.paleHarbor).siegeSince.has_value());
  }

  // A guard of 1 at Farpoint, 2 dug in, refuses a raider of 4. Inside the walls it is taken inside
  // and lost when the settlement falls; under withdraw it leaves whole for Pale Harbor.
  TEST_METHOD(AGuardAtWorseThanItsOddsFollowsTheGuardRule)
  {
    for (const CommonLogic::GuardRule rule : {CommonLogic::GuardRule::InsideTheWalls, CommonLogic::GuardRule::Withdraw})
    {
      EmptyPale pale;
      GameLogic::Universe& universe = pale.universe;
      universe.SetGuardRule(rule);
      const ForceId guard = universe.AddForce(PLAYER_EMPIRE, 1, FARPOINT);
      const ForceId raider = RaiderArriving(universe, 4, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
      const SimTime arrives = ArrivalOf(universe, raider);
      static_cast<void>(universe.AdvanceTo(arrives));

      const GameLogic::World& world = universe.Truth();
      Assert::AreEqual(4, world.ForceAt(raider).strengthPoints);
      Assert::IsTrue(world.SettlementAt(pale.farpoint).siegeSince == arrives);
      const SimTime falls = arrives + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS);
      if (rule == CommonLogic::GuardRule::InsideTheWalls)
      {
        Assert::IsTrue(world.ForceAt(guard).inside);
        Assert::IsTrue(world.DockedAt(guard, arrives) == FARPOINT);
        static_cast<void>(universe.AdvanceTo(falls));
        Assert::AreEqual(0, universe.Truth().ForceAt(guard).strengthPoints);
      }
      else
      {
        Assert::IsFalse(world.ForceAt(guard).inside);
        Assert::IsTrue(DestinationOf(world, guard) == PALE_HARBOR);
        static_cast<void>(universe.AdvanceTo(falls));
        Assert::AreEqual(1, universe.Truth().ForceAt(guard).strengthPoints);
      }
    }
  }

  // A force that arrives and leaves at once is still seen braking on the leg it flew, by a sensor
  // whose light from it left before it arrived.
  TEST_METHOD(AForceThatLeavesAgainIsSeenOnTheLegItFlew)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const ForceId raider = RaiderArriving(universe, 2, PALE_HARBOR, FARPOINT, SimTime::Start() + SimDuration::Hours(4));
    const SimTime arrives = ArrivalOf(universe, raider);
    const SimTime sweep = arrives + SimDuration::Milliseconds(500);
    static_cast<void>(universe.AdvanceTo(sweep - SimDuration::Seconds(CommonLogic::SENSOR_SWEEP_SECONDS)));
    const PlaceId pale = universe.AddRegion(PLAYER_EMPIRE, PALE_HARBOR);
    const std::optional<CommonLogic::SensorId> sensor = universe.AddSensor(PLAYER_EMPIRE, PALE_HARBOR, pale, GameLogic::PaleHarborReach());
    Assert::IsTrue(sensor.has_value());

    static_cast<void>(universe.AdvanceTo(arrives));
    Assert::IsTrue(universe.Dispatch(raider, PALE_HARBOR, ONE_G));
    Assert::IsTrue(universe.Truth().ForceAt(raider).previousLeg.has_value());
    static_cast<void>(universe.AdvanceTo(sweep));

    const std::vector<GameLogic::Sighting>& inView = universe.Truth().SensorAt(sensor.value_or(CommonLogic::SensorId{})).inView;
    Assert::AreEqual(std::size_t{1}, inView.size());
    Assert::IsTrue(inView.front().lastSeen.lightLeft < arrives);
    Assert::IsTrue(inView.front().lastSeen.braking);
  }

  // Under withdraw, a guard with no other settlement in its region is taken inside after all.
  TEST_METHOD(AGuardWithNowhereToWithdrawToIsTakenInside)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId region = universe.AddRegion(PLAYER_EMPIRE, FARPOINT);
    static_cast<void>(Settle(universe, FARPOINT, region, SettlementKind::Outpost));
    universe.SetHostile(PLAYER_EMPIRE, RAIDER_EMPIRE);
    universe.SetGuardRule(CommonLogic::GuardRule::Withdraw);
    const ForceId guard = universe.AddForce(PLAYER_EMPIRE, 1, FARPOINT);
    const ForceId raider = RaiderArriving(universe, 4, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    static_cast<void>(universe.AdvanceTo(ArrivalOf(universe, raider)));
    Assert::IsTrue(universe.Truth().ForceAt(guard).inside);
  }
};

// MvpPlan S4.3: sieges, the sack, the last transmission and the response budget.
TEST_CLASS(SiegeTests)
{
public:
  TEST_METHOD(TheClocksAreADayThreeDaysAndAWeekAtHalla)
  {
    Assert::IsTrue(CommonLogic::SiegeClock(SettlementKind::Outpost) == SimDuration::Hours(24));
    Assert::IsTrue(CommonLogic::SiegeClock(SettlementKind::Developed) == SimDuration::Hours(72));
    Assert::IsTrue(CommonLogic::SiegeClock(SettlementKind::Home) == SimDuration::Days(7));

    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId pale = universe.AddRegion(PLAYER_EMPIRE, PALE_HARBOR);
    const PlaceId home = universe.AddRegion(PLAYER_EMPIRE, HALLA);
    const SettlementId outpost = Settle(universe, FARPOINT, pale, SettlementKind::Outpost);
    const SettlementId developed = Settle(universe, PALE_HARBOR, pale, SettlementKind::Developed);
    const SettlementId halla = Settle(universe, HALLA, home, SettlementKind::Home);
    universe.SetHostile(PLAYER_EMPIRE, RAIDER_EMPIRE);
    const SimTime noon = SimTime::Start() + SimDuration::Hours(6);
    const ForceId atOutpost = RaiderArriving(universe, 2, ASHFALL, FARPOINT, noon);
    const ForceId atDeveloped = RaiderArriving(universe, 2, ASHFALL, PALE_HARBOR, noon);
    const ForceId atHalla = RaiderArriving(universe, 2, ASHFALL, HALLA, noon);

    const auto fallsAt = [&](SettlementId _settlement, ForceId _raider, SimDuration _clock)
    {
      const SimTime falls = ArrivalOf(universe, _raider) + _clock;
      static_cast<void>(universe.AdvanceTo(falls - SimDuration::Milliseconds(1)));
      Assert::IsFalse(universe.Truth().SettlementAt(_settlement).outputStoppedUntil.has_value());
      static_cast<void>(universe.AdvanceTo(falls));
      Assert::IsTrue(universe.Truth().SettlementAt(_settlement).outputStoppedUntil.has_value());
      return falls;
    };
    static_cast<void>(fallsAt(outpost, atOutpost, SimDuration::Hours(24)));
    static_cast<void>(fallsAt(developed, atDeveloped, SimDuration::Hours(72)));
    const SimTime plundered = fallsAt(halla, atHalla, SimDuration::Days(7));

    // Halla cannot fall: the raiders stay, and its clock starts again.
    Assert::IsTrue(universe.Truth().DockedAt(atHalla, plundered) == HALLA);
    Assert::IsTrue(universe.Truth().SettlementAt(halla).siegeSince == plundered);
  }

  TEST_METHOD(TheClockRestartsWhenTheBesiegerLeaves)
  {
    EmptyPale pale;
    GameLogic::Universe& universe = pale.universe;
    const ForceId raider = RaiderArriving(universe, 2, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const SimTime arrives = ArrivalOf(universe, raider);
    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Hours(20)));
    Assert::IsTrue(universe.Truth().SettlementAt(pale.farpoint).siegeSince == arrives);

    Assert::IsTrue(universe.Dispatch(raider, ASHFALL, ONE_G));
    Assert::IsFalse(universe.Truth().SettlementAt(pale.farpoint).siegeSince.has_value());

    // A second raider comes before the first clock would have run out: its clock is its own.
    const ForceId second = RaiderArriving(universe, 2, ASHFALL, FARPOINT, arrives + SimDuration::Hours(22));
    const SimTime secondArrives = ArrivalOf(universe, second);
    Assert::IsTrue(secondArrives < arrives + SimDuration::Hours(24));
    const SimTime falls = secondArrives + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS);
    static_cast<void>(universe.AdvanceTo(falls - SimDuration::Milliseconds(1)));
    Assert::IsTrue(universe.Truth().SettlementAt(pale.farpoint).siegeSince == secondArrives);
    Assert::IsFalse(universe.Truth().SettlementAt(pale.farpoint).outputStoppedUntil.has_value());
    static_cast<void>(universe.AdvanceTo(falls));
    Assert::IsTrue(universe.Truth().SettlementAt(pale.farpoint).outputStoppedUntil.has_value());
  }

  // A relief of 4 from Pale Harbor finds a raider of 2 at Farpoint, which refuses and goes: the clock
  // stops. A second raider later starts it afresh. The Pale's reserve stays until it is ordered, so
  // that the relief is the test's.
  TEST_METHOD(TheClockRestartsOnRelief)
  {
    EmptyPale pale;
    GameLogic::Universe& universe = pale.universe;
    CommonLogic::Doctrine stay;
    stay.Stand(CommonLogic::Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(pale.region, stay));
    const ForceId relief = universe.AddForce(PLAYER_EMPIRE, 4, PALE_HARBOR);
    const ForceId raider = RaiderArriving(universe, 2, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const SimTime arrives = ArrivalOf(universe, raider);
    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Hours(10)));
    Assert::IsTrue(universe.Dispatch(relief, FARPOINT, ONE_G));
    const SimTime relieved = ArrivalOf(universe, relief);
    static_cast<void>(universe.AdvanceTo(relieved));
    Assert::IsFalse(universe.Truth().SettlementAt(pale.farpoint).siegeSince.has_value());
    Assert::AreEqual(2, universe.Truth().ForceAt(raider).strengthPoints);

    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Days(2)));
    Assert::IsFalse(universe.Truth().SettlementAt(pale.farpoint).outputStoppedUntil.has_value());

    Assert::IsTrue(universe.Dispatch(relief, PALE_HARBOR, ONE_G));
    const ForceId second = RaiderArriving(universe, 2, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Days(3));
    static_cast<void>(universe.AdvanceTo(ArrivalOf(universe, second)));
    Assert::IsTrue(universe.Truth().SettlementAt(pale.farpoint).siegeSince == ArrivalOf(universe, second));
  }

  // Farpoint's last transmission reaches the Pale at once, and the seat by way of it.
  TEST_METHOD(ASackedSettlementSendsItsLastTransmission)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const SimTime falls = ArrivalOf(universe, raider) + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS);
    static_cast<void>(universe.AdvanceTo(falls + SimDuration::Minutes(1)));
    Assert::AreEqual(std::size_t{1}, universe.Truth().PlaceAt(desk.pale).view.LastTransmissions().size());
    Assert::AreEqual(std::size_t{0}, universe.View(desk.seat).LastTransmissions().size());

    static_cast<void>(universe.AdvanceTo(falls + SimDuration::Hours(6)));
    const auto transmissions = universe.View(desk.seat).LastTransmissions();
    Assert::AreEqual(std::size_t{1}, transmissions.size());
    const CommonLogic::LastTransmission& last = transmissions[0].transmission;
    Assert::IsTrue(last.settlement == FARPOINT && last.fell == falls && !last.plundered);
    Assert::AreEqual(std::int64_t{75}, last.materialsTakenTenths);
    Assert::AreEqual(universe.Truth().ForceAt(raider).cargoPropellantTenths, last.propellantTakenTenths);
    Assert::IsTrue(transmissions[0].received - falls > SimDuration::Hours(4));
  }

  // Section 12's table of shortest warnings, from each sensor's coasting reach.
  TEST_METHOD(TheShortestWarningsOfSectionTwelve)
  {
    const GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const auto warning = [&](SettlementId _settlement)
    { return std::round(Minutes(desk.universe.ResponseBudgetOf(_settlement, desk.seat).shortestWarning)); };
    Assert::AreEqual(106.0, warning(desk.halla));
    Assert::AreEqual(75.0, warning(desk.vesperWorks));
    Assert::AreEqual(53.0, warning(desk.paleHarbor));
    Assert::AreEqual(34.0, warning(desk.farpoint));
  }

  TEST_METHOD(AtTheStartPaleHarborCannotBeRelievedAndFarpointAndBraskHold)
  {
    const GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const CommonLogic::ResponseBudget harbor = desk.universe.ResponseBudgetOf(desk.paleHarbor, desk.seat);
    Assert::IsTrue(harbor.line == ResponseLine::CannotBeRelieved);
    Assert::IsTrue(harbor.help.has_value());
    Assert::AreEqual(17.0, std::floor(harbor.help.value_or(SimDuration{}).InDays()));
    Assert::IsTrue(harbor.clock == SimDuration::Hours(72));

    Assert::IsTrue(desk.universe.ResponseBudgetOf(desk.farpoint, desk.seat).line == ResponseLine::HoldsWithoutYou);
    Assert::IsTrue(desk.universe.ResponseBudgetOf(desk.brask, desk.seat).line == ResponseLine::HoldsWithoutYou);
  }

  TEST_METHOD(WithThePaleGuardSentAwayFarpointCannotBeRelieved)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    Assert::IsTrue(desk.universe.Dispatch(desk.paleGuard, HALLA, ONE_G));
    Assert::IsTrue(desk.universe.ResponseBudgetOf(desk.farpoint, desk.seat).line == ResponseLine::CannotBeRelieved);
  }

  // A sensor of Pale Harbor's reach built at Farpoint: the warning grows, and the line does not change.
  TEST_METHOD(ASensorAtFarpointChangesItsWarningAndNotItsLine)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const CommonLogic::ResponseBudget before = desk.universe.ResponseBudgetOf(desk.farpoint, desk.seat);
    Assert::IsTrue(desk.universe.AddSensor(PLAYER_EMPIRE, FARPOINT, desk.pale, GameLogic::PaleHarborReach()).has_value());
    const CommonLogic::ResponseBudget after = desk.universe.ResponseBudgetOf(desk.farpoint, desk.seat);
    Assert::AreEqual(34.0, std::round(Minutes(before.shortestWarning)));
    Assert::AreEqual(53.0, std::round(Minutes(after.shortestWarning)));
    Assert::IsTrue(before.line == after.line);
  }

  // ADR-006: saved in the middle of a siege, with a raider loaded and output stopped, a run that is
  // loaded and caught up is the run that was not.
  TEST_METHOD(ARunSavedUnderSiegeCatchesUpToTheSameState)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ForceId first = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    static_cast<void>(RaiderArriving(universe, 2, ASHFALL, HALLA, SimTime::Start() + SimDuration::Hours(30)));
    const SimTime saved = ArrivalOf(universe, first) + SimDuration::Hours(30);
    const SimTime end = SimTime::Start() + SimDuration::Days(9);

    GameLogic::Universe straight = universe;
    static_cast<void>(straight.AdvanceTo(end));

    static_cast<void>(universe.AdvanceTo(saved));
    const NeuronCore::SaveArchive written = universe.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    if (loaded.has_value())
    {
      Assert::AreEqual(universe.StateHash(), loaded->StateHash());
      static_cast<void>(loaded->AdvanceTo(end));
      Assert::AreEqual(straight.StateHash(), loaded->StateHash());
    }
  }
};

} // namespace GameLogicTests
