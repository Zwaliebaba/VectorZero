#include "pch.h"

#include "Arden.h"
#include "Flight.h"
#include "SimTime.h"
#include "Valen.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

constexpr std::array<std::int32_t, 3> THRUSTS_MILLI_G = {1'000, 300, 100};

[[nodiscard]] CommonLogic::BodyId Find(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("No body of that name in Arden.");
  }
  return *body;
}

[[nodiscard]] CommonLogic::Flight Plan(const CommonLogic::StarSystem& _system, std::string_view _from, std::string_view _to,
                                       SimTime _departure, std::int32_t _thrustMilliG)
{
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(_system, Find(_system, _from), Find(_system, _to), _departure, {_thrustMilliG, std::nullopt});
  if (!flight.has_value())
  {
    throw std::logic_error("The flight was refused.");
  }
  return *flight;
}

[[nodiscard]] double RoundedToTenth(double _value)
{
  return std::round(_value * 10.0) / 10.0;
}

[[nodiscard]] double Hours(const CommonLogic::Flight& _flight)
{
  return (_flight.arrival - _flight.departure).InHours();
}

[[nodiscard]] double Days(const CommonLogic::Flight& _flight)
{
  return (_flight.arrival - _flight.departure).InDays();
}

struct InGroupRow
{
  std::string_view from;
  std::string_view to;
  std::array<double, 3> hours;
};

struct BetweenGroupsRow
{
  std::string_view from;
  std::string_view to;
  std::array<double, 3> days;
  std::array<std::int64_t, 3> propellantTenthsPerPoint;
};

// MvpPlan section 12, "Inside the groups".
constexpr std::array<InGroupRow, 6> IN_GROUP_TABLE = {{
  {"Halla", "Brask", {3.5, 6.5, 11.2}},
  {"Halla", "Tuve", {4.5, 8.3, 14.3}},
  {"Brask", "Tuve", {5.3, 9.7, 16.8}},
  {"Vesper Works", "Vesper Cut", {3.1, 5.6, 9.7}},
  {"Vesper Works", "Ashfall", {3.1, 5.6, 9.7}},
  {"Pale Harbor", "Farpoint", {3.1, 5.6, 9.7}},
}};

// MvpPlan section 12, "Between the groups" and "Propellant", at the start of the run.
constexpr std::array<BetweenGroupsRow, 3> BETWEEN_GROUPS_TABLE = {{
  {"Halla", "Vesper Works", {4.4, 8.1, 14.0}, {41, 23, 13}},
  {"Halla", "Pale Harbor", {17.2, 31.3, 54.3}, {160, 88, 51}},
  {"Vesper Works", "Pale Harbor", {17.2, 31.3, 54.3}, {160, 88, 51}},
}};

} // namespace

// MvpPlan S1.3: journeys inside a group and between groups, the burn-coast-brake profile, the
// approaches, and propellant.
TEST_CLASS(FlightTests)
{
public:
  TEST_METHOD(InsideAGroupTheTableHolds)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    for (const InGroupRow& row : IN_GROUP_TABLE)
    {
      for (std::size_t column = 0; column < THRUSTS_MILLI_G.size(); ++column)
      {
        const CommonLogic::Flight flight = Plan(arden, row.from, row.to, SimTime::Start(), THRUSTS_MILLI_G[column]);
        Assert::IsTrue(flight.insideGroup);
        Assert::AreEqual(row.hours[column], RoundedToTenth(Hours(flight)), 1e-9);
      }
    }
  }

  TEST_METHOD(InsideAGroupTheDateMakesNoDifference)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::Flight first = Plan(arden, "Brask", "Tuve", SimTime::Start(), 300);
    for (const std::int64_t day : {3, 14, 200})
    {
      const CommonLogic::Flight later = Plan(arden, "Brask", "Tuve", SimTime::Start() + SimDuration::Days(day), 300);
      Assert::IsTrue(later.arrival - later.departure == first.arrival - first.departure);
      Assert::AreEqual(first.distanceMeters, later.distanceMeters, 0.0);
    }
  }

  // D195, ADR-044: between two real moons of a group the ship keeps the velocity of the moon it
  // leaves and flies to where the other will be. At the start, in conjunction, Cradle to Veil at 1 g
  // is 3 h 29, close to 3.1's 3 h 33; at opposition it is far longer; the flight begins at Cradle and
  // ends at Veil, wherever they are.
  TEST_METHOD(BetweenMoonsTheShipKeepsItsMoonsVelocity)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const CommonLogic::BodyId cradle = valen.FindBody("Cradle").value_or(CommonLogic::BodyId{});
    const CommonLogic::BodyId veil = valen.FindBody("Veil").value_or(CommonLogic::BodyId{});
    for (const std::int64_t hours : {0, 7 * 24, 13 * 24})
    {
      const SimTime departure = SimTime::Start() + SimDuration::Hours(hours);
      const std::optional<CommonLogic::Flight> planned = CommonLogic::PlanFlight(valen, cradle, veil, departure, {1'000, std::nullopt});
      Assert::IsTrue(planned.has_value());
      const CommonLogic::Flight flight = planned.value_or(CommonLogic::Flight{});
      Assert::IsTrue(flight.insideGroup);
      const CommonLogic::Vec2 moonVelocity = valen.BodyAt(cradle).orbit.value_or(CommonLogic::Orbit{}).VelocityAt(departure.InSeconds());
      Assert::AreEqual(0.0, (flight.frameVelocityMetersPerSecond - moonVelocity).Length(), 1e-6);
      Assert::AreEqual(
        0.0,
        (CommonLogic::FlightPositionAt(valen, flight, departure.InSeconds()) - valen.BodyPositionAt(cradle, departure.InSeconds()))
          .Length(),
        1.0);
      Assert::AreEqual(
        0.0,
        (CommonLogic::FlightPositionAt(valen, flight, flight.arrival.InSeconds()) - valen.BodyPositionAt(veil, flight.arrival.InSeconds()))
          .Length(),
        1'000.0);
      if (hours == 0)
      {
        Assert::AreEqual(3.0 * 60.0 + 29.0, (flight.arrival - flight.departure).InSeconds() / 60.0, 1.0);
      }
      else
      {
        Assert::IsTrue((flight.arrival - flight.departure) > SimDuration::Hours(6));
      }
      Assert::IsTrue((flight.arrival - flight.departure) < SimDuration::Hours(13));
    }
  }

  TEST_METHOD(BetweenGroupsTheTableHoldsAtTheStart)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    for (const BetweenGroupsRow& row : BETWEEN_GROUPS_TABLE)
    {
      for (std::size_t column = 0; column < THRUSTS_MILLI_G.size(); ++column)
      {
        const CommonLogic::Flight flight = Plan(arden, row.from, row.to, SimTime::Start(), THRUSTS_MILLI_G[column]);
        Assert::IsFalse(flight.insideGroup);
        Assert::AreEqual(row.days[column], RoundedToTenth(Days(flight)), 1e-9);
        Assert::AreEqual(row.propellantTenthsPerPoint[column], CommonLogic::PropellantChargeTenths(flight, 1));
      }
    }
  }

  // "Over seven days the drift is under a tenth of a day" (section 12), and still small on day 14.
  TEST_METHOD(BetweenGroupsTheTimesDriftSlowly)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    for (const BetweenGroupsRow& row : BETWEEN_GROUPS_TABLE)
    {
      for (std::size_t column = 0; column < THRUSTS_MILLI_G.size(); ++column)
      {
        const double start = Days(Plan(arden, row.from, row.to, SimTime::Start(), THRUSTS_MILLI_G[column]));
        const double week = Days(Plan(arden, row.from, row.to, SimTime::Start() + SimDuration::Days(7), THRUSTS_MILLI_G[column]));
        const double fortnight = Days(Plan(arden, row.from, row.to, SimTime::Start() + SimDuration::Days(14), THRUSTS_MILLI_G[column]));
        Assert::IsTrue(std::abs(week - start) < 0.1);
        Assert::IsTrue(std::abs(fortnight - start) < 0.2);
      }
    }
  }

  // The solver converges for every ordered pair of groups, at each thrust, for a hundred
  // departures across a year: the arrival is the first millisecond at which the flight fits.
  TEST_METHOD(TheSolverConvergesForEveryPairAndThrust)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    constexpr std::array<std::string_view, 3> HUBS = {"Halla", "Vesper Works", "Pale Harbor"};
    for (const std::string_view from : HUBS)
    {
      for (const std::string_view to : HUBS)
      {
        if (from == to)
        {
          continue;
        }
        for (const std::int32_t thrust : THRUSTS_MILLI_G)
        {
          for (std::int64_t departure = 0; departure < 100; ++departure)
          {
            const SimTime leaving = SimTime::Start() + SimDuration::Hours(departure * 87);
            const CommonLogic::Flight flight = Plan(arden, from, to, leaving, thrust);
            const CommonLogic::GroupId target = arden.BodyAt(Find(arden, to)).group;

            // The flight to where the destination is at the arrival fits in the time taken...
            const double taken = (flight.arrival - flight.departure).InSeconds();
            Assert::IsTrue(flight.FlightSeconds() <= taken);
            Assert::IsTrue(CommonLogic::Distance(flight.endMeters, arden.GroupCenterAt(target, flight.arrival.InSeconds())) < 1e-3);

            // ...and a millisecond earlier, the flight to where it is then does not.
            const SimTime earlier = flight.arrival - SimDuration::Milliseconds(1);
            const double distance = CommonLogic::Distance(flight.startMeters, arden.GroupCenterAt(target, earlier.InSeconds()));
            const double needed = 2.0 * std::sqrt(distance / flight.accelerationMetersPerSecondSquared);
            Assert::IsTrue(needed > (earlier - flight.departure).InSeconds());
          }
        }
      }
    }
  }

  TEST_METHOD(BurnCoastBrakeTakesLongerAndCostsLess)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Find(arden, "Halla");
    const CommonLogic::BodyId brask = Find(arden, "Brask");
    const CommonLogic::FlightProfile coasting{1'000, SimDuration::Hours(1)};
    const std::optional<CommonLogic::Flight> planned = CommonLogic::PlanFlight(arden, halla, brask, SimTime::Start(), coasting);
    if (!planned.has_value())
    {
      throw std::logic_error("The burn-coast-brake flight was refused.");
    }
    const CommonLogic::Flight& flight = *planned;

    // 400,000 km at 1 g with an hour's burn at each end: 1.27e8 m under the drive, the rest coasted.
    const double a = flight.accelerationMetersPerSecondSquared;
    Assert::AreEqual(3'600.0, flight.burnSeconds, 1e-9);
    Assert::AreEqual((400'000'000.0 - a * 3'600.0 * 3'600.0) / (a * 3'600.0), flight.coastSeconds, 1e-6);
    Assert::AreEqual(2.0 * a * 3'600.0, flight.DeltaVMetersPerSecond(), 1e-9);

    const double leave = flight.departure.InSeconds();
    Assert::IsTrue(flight.PhaseAt(leave - 1.0) == CommonLogic::DrivePhase::Docked);
    Assert::IsTrue(flight.PhaseAt(leave + 1'800.0) == CommonLogic::DrivePhase::Accelerating);
    Assert::IsTrue(flight.PhaseAt(leave + 7'200.0) == CommonLogic::DrivePhase::Coasting);
    Assert::IsTrue(flight.PhaseAt(leave + flight.FlightSeconds() - 60.0) == CommonLogic::DrivePhase::Braking);
    Assert::IsTrue(flight.PhaseAt(leave + flight.FlightSeconds()) == CommonLogic::DrivePhase::Arrived);
    Assert::AreEqual(a * 3'600.0, flight.SpeedMetersPerSecondAt(leave + 7'200.0), 1e-9);
    Assert::AreEqual(flight.distanceMeters, flight.DistanceCoveredMetersAt(leave + flight.FlightSeconds()), 1e-3);

    const CommonLogic::Flight direct = Plan(arden, "Halla", "Brask", SimTime::Start(), 1'000);
    Assert::IsTrue(flight.arrival > direct.arrival);
    Assert::IsTrue(flight.DeltaVMetersPerSecond() < direct.DeltaVMetersPerSecond());

    // Between groups too: a raider that burns a day at each end and coasts dark in between.
    const std::optional<CommonLogic::Flight> dark =
      CommonLogic::PlanFlight(arden, Find(arden, "Vesper Works"), halla, SimTime::Start(), {1'000, SimDuration::Days(1)});
    if (!dark.has_value())
    {
      throw std::logic_error("The dark flight was refused.");
    }
    Assert::IsTrue(dark->coastSeconds > 0.0);
    Assert::IsTrue(dark->arrival > Plan(arden, "Vesper Works", "Halla", SimTime::Start(), 1'000).arrival);
  }

  TEST_METHOD(PositionsFollowTheFlight)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::Flight inside = Plan(arden, "Halla", "Tuve", SimTime::Start() + SimDuration::Days(2), 1'000);
    const double leave = inside.departure.InSeconds();
    const double land = leave + inside.FlightSeconds();
    Assert::IsTrue(
      CommonLogic::Distance(CommonLogic::FlightPositionAt(arden, inside, leave), arden.BodyPositionAt(Find(arden, "Halla"), leave)) < 1e-3);
    Assert::IsTrue(
      CommonLogic::Distance(CommonLogic::FlightPositionAt(arden, inside, land), arden.BodyPositionAt(Find(arden, "Tuve"), land)) < 1e-3);

    const CommonLogic::Flight between = Plan(arden, "Halla", "Vesper Works", SimTime::Start(), 1'000);
    const double middle = between.departure.InSeconds() + between.FlightSeconds() / 2.0;
    const CommonLogic::Vec2 halfway = (between.startMeters + between.endMeters) * 0.5;
    Assert::IsTrue(CommonLogic::Distance(CommonLogic::FlightPositionAt(arden, between, middle), halfway) < 1.0);
  }

  TEST_METHOD(TheApproachesAreTheFirstAndLastDayBetweenGroupsAndAllOfAFlightInside)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::Flight between = Plan(arden, "Halla", "Vesper Works", SimTime::Start(), 1'000);
    Assert::IsFalse(between.InApproachesAt(between.departure - SimDuration::Milliseconds(1)));
    Assert::IsTrue(between.InApproachesAt(between.departure));
    Assert::IsTrue(between.InApproachesAt(between.departure + SimDuration::Hours(24)));
    Assert::IsFalse(between.InApproachesAt(between.departure + SimDuration::Hours(25)));
    Assert::IsFalse(between.InApproachesAt(between.arrival - SimDuration::Hours(25)));
    Assert::IsTrue(between.InApproachesAt(between.arrival - SimDuration::Hours(23)));
    Assert::IsTrue(between.InApproachesAt(between.arrival));
    Assert::IsFalse(between.InApproachesAt(between.arrival + SimDuration::Milliseconds(1)));

    const CommonLogic::Flight inside = Plan(arden, "Pale Harbor", "Farpoint", SimTime::Start(), 100);
    for (const double fraction : {0.0, 0.5, 1.0})
    {
      const SimDuration into = SimDuration::Milliseconds(
        static_cast<std::int64_t>(fraction * static_cast<double>((inside.arrival - inside.departure).InMilliseconds())));
      Assert::IsTrue(inside.InApproachesAt(inside.departure + into));
    }
  }

  TEST_METHOD(PropellantIsChargedOnTheWholeForce)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    // Inside a group, the listed cost per point: 0.2 above 0.3 g, 0.1 at or below it.
    Assert::AreEqual(std::int64_t{6}, CommonLogic::PropellantChargeTenths(Plan(arden, "Halla", "Tuve", SimTime::Start(), 1'000), 3));
    Assert::AreEqual(std::int64_t{3}, CommonLogic::PropellantChargeTenths(Plan(arden, "Halla", "Tuve", SimTime::Start(), 300), 3));
    Assert::AreEqual(std::int64_t{3}, CommonLogic::PropellantChargeTenths(Plan(arden, "Halla", "Tuve", SimTime::Start(), 100), 3));

    // Between groups the force is rounded as a whole: six points Home to Vesper at 0.3 g burn
    // 13.56 units, charged as 13.6, where six times the rounded 2.3 a point would be 13.8.
    const CommonLogic::Flight homeToVesper = Plan(arden, "Halla", "Vesper Works", SimTime::Start(), 300);
    Assert::AreEqual(std::int64_t{136}, CommonLogic::PropellantChargeTenths(homeToVesper, 6));
    Assert::AreEqual(std::int64_t{0}, CommonLogic::PropellantChargeTenths(homeToVesper, 0));
  }

  TEST_METHOD(ImpossibleFlightsAreRefused)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Find(arden, "Halla");
    const CommonLogic::BodyId works = Find(arden, "Vesper Works");
    Assert::IsFalse(CommonLogic::PlanFlight(arden, halla, halla, SimTime::Start(), {}).has_value());
    Assert::IsFalse(CommonLogic::PlanFlight(arden, halla, works, SimTime::Start(), {0, std::nullopt}).has_value());
    Assert::IsFalse(CommonLogic::PlanFlight(arden, halla, works, SimTime::Start(), {1'000, SimDuration{}}).has_value());

    // A second's burn at 0.1 g leaves a coast of a metre a second: slower than Vesper moves round
    // Arden, so there is no single arrival time to give.
    Assert::IsFalse(CommonLogic::PlanFlight(arden, halla, works, SimTime::Start(), {100, SimDuration::Seconds(1)}).has_value());
  }
};

} // namespace CommonLogicTests
