#include "pch.h"

#include "Fight.h"
#include "Flight.h"
#include "RaidPlan.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::RaidBehavior;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 14;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};
constexpr BodyId FARPOINT{7};

[[nodiscard]] double AuBetween(const CommonLogic::StarSystem& _system, BodyId _a, BodyId _b, SimTime _at)
{
  return CommonLogic::Distance(_system.BodyPositionAt(_a, _at.InSeconds()), _system.BodyPositionAt(_b, _at.InSeconds())) /
         CommonLogic::METERS_PER_AU;
}

/// _flight, which a raid has from the moment it is added.
[[nodiscard]] const CommonLogic::Flight& Planned(const std::optional<CommonLogic::Flight>& _flight)
{
  if (!_flight.has_value())
  {
    throw std::logic_error("The flight was not planned.");
  }
  return *_flight;
}

/// A body and a moment at which a convoy can be met.
struct Meeting
{
  BodyId body;
  SimTime time;
};

/// The first seed from SEED whose plan, drawn for a desk with section 12's convoys, has a raid with
/// _behavior.
[[nodiscard]] std::uint64_t SeedWith(RaidBehavior _behavior)
{
  for (std::uint64_t seed = SEED; seed < SEED + 50; ++seed)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(seed, STREAM);
    GameLogic::AddConvoys(desk);
    for (const GameLogic::Raid& raid : GameLogic::GenerateRaidPlan(desk, seed).raids)
    {
      if (raid.behavior == _behavior)
      {
        return seed;
      }
    }
  }
  throw std::logic_error("No plan has a raid of that behavior.");
}

} // namespace

// MvpPlan S4.9 and section 14: the seeded raid generator, and a plan put into the Ruler's Desk
// (ADR-014).
TEST_CLASS(RaidPlanTests)
{
public:
  // The same seed draws the same plan, and another seed another.
  TEST_METHOD(APlanIsDrawnFromItsSeedAlone)
  {
    const GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const GameLogic::RulersDesk other = GameLogic::MakeRulersDesk(SEED + 1, STREAM + 1);
    const std::string plan = GameLogic::FormatRaidPlan(GameLogic::GenerateRaidPlan(desk, SEED), desk.universe.System());
    Assert::AreEqual(plan.c_str(), GameLogic::FormatRaidPlan(GameLogic::GenerateRaidPlan(other, SEED), other.universe.System()).c_str());
    Assert::IsFalse(plan == GameLogic::FormatRaidPlan(GameLogic::GenerateRaidPlan(desk, SEED + 1), desk.universe.System()));
    Assert::IsTrue(plan.starts_with("seed 20261205\nbase "));
  }

  // Some generated fortnights have none of section 12's convoys due (the owner's decision of
  // 5 December 2026, ADR-011): drawn from the seed alone, on a stream of its own, in about
  // NO_CONVOY_FORTNIGHT_PERCENT of seeds. Of the 2,000 seeds from 20,260,000, 496 have none.
  TEST_METHOD(SomeFortnightsHaveNoConvoyDue)
  {
    std::int32_t none = 0;
    for (std::uint64_t seed = 20'260'000; seed < 20'262'000; ++seed)
    {
      none += GameLogic::ConvoysDue(seed) ? 0 : 1;
    }
    Assert::AreEqual(496, none);
    Assert::IsTrue(GameLogic::ConvoysDue(SEED));
    Assert::IsFalse(GameLogic::ConvoysDue(7));
  }

  // Section 14: the base is a body of its own, in a group of its own, between 0.3 and 1 AU from
  // Vesper Works for the whole plan, with a guard of 2 to 4 and a sensor of Pale Harbor's class.
  TEST_METHOD(TheBaseIsABodyOfItsOwnNearVesper)
  {
    for (std::uint64_t seed = SEED; seed < SEED + 8; ++seed)
    {
      GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(seed, STREAM);
      const GameLogic::RaidPlan plan = GameLogic::GenerateRaidPlan(desk, seed);
      const std::size_t bodies = desk.universe.System().BodyCount();
      const GameLogic::RaiderForces forces = GameLogic::ApplyRaidPlan(desk, plan);
      const CommonLogic::StarSystem& system = desk.universe.System();

      Assert::AreEqual(bodies + 1, system.BodyCount());
      Assert::AreEqual(std::size_t{forces.base.index}, bodies);
      for (std::size_t body = 0; body < bodies; ++body)
      {
        Assert::IsFalse(system.SameGroup(forces.base, BodyId{static_cast<std::uint16_t>(body)}));
      }
      Assert::AreEqual(0.001 * plan.base.distanceMilliAu, AuBetween(system, forces.base, VESPER_WORKS, SimTime::Start()), 1e-9);
      for (std::int64_t day = 0; day <= CommonLogic::RAID_PLAN_DAYS; ++day)
      {
        const double au = AuBetween(system, forces.base, VESPER_WORKS, SimTime::Start() + SimDuration::Days(day));
        Assert::IsTrue(au >= 0.3 && au <= 1.0);
      }

      const GameLogic::World& world = desk.universe.Truth();
      Assert::IsTrue(plan.base.guardPoints >= 2 && plan.base.guardPoints <= 4);
      Assert::AreEqual(plan.base.guardPoints, world.ForceAt(forces.guard).strengthPoints);
      Assert::IsTrue(world.DockedAt(forces.guard, SimTime::Start()) == forces.base);
      const GameLogic::Sensor& sensor = world.SensorAt(forces.sensor);
      Assert::IsTrue(sensor.empire == GameLogic::RAIDER_EMPIRE && sensor.body == forces.base && sensor.region == forces.region);
      Assert::AreEqual(GameLogic::PaleHarborReach().lowBurnMeters, sensor.reach.lowBurnMeters);
    }
  }

  // One raid arrives in each two-day slot of the fortnight, its strength, thrust and odds drawn from
  // their ranges. Each was planned back from its arrival on its own date: the flight that leaves at
  // its start, as late as three weeks before the run, arrives inside the slot.
  TEST_METHOD(OneRaidArrivesInEachSlotOfTheFortnight)
  {
    for (std::uint64_t seed = SEED; seed < SEED + 8; ++seed)
    {
      GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(seed, STREAM);
      const GameLogic::RaidPlan plan = GameLogic::GenerateRaidPlan(desk, seed);
      const GameLogic::RaiderForces forces = GameLogic::ApplyRaidPlan(desk, plan);
      const GameLogic::World& world = desk.universe.Truth();

      Assert::AreEqual(std::size_t{7}, plan.raids.size());
      std::set<std::int64_t> slots;
      for (std::size_t index = 0; index < plan.raids.size(); ++index)
      {
        const GameLogic::Raid& raid = plan.raids[index];
        Assert::IsTrue(index == 0 || plan.raids[index - 1].start <= raid.start);
        Assert::AreEqual(std::int64_t{0}, raid.start.InMilliseconds() % CommonLogic::MILLISECONDS_PER_MINUTE);
        Assert::IsTrue(raid.strengthPoints >= 1 && raid.strengthPoints <= 12);
        Assert::IsTrue(raid.behavior != RaidBehavior::Convoy); // no convoys on this desk
        if (raid.behavior == RaidBehavior::Low)
        {
          Assert::IsTrue(raid.thrustMilliG >= 100 && raid.thrustMilliG <= CommonLogic::LOW_BURN_CEILING_MILLI_G);
        }
        else
        {
          Assert::IsTrue(raid.thrustMilliG > CommonLogic::LOW_BURN_CEILING_MILLI_G && raid.thrustMilliG <= 1'000);
        }

        const GameLogic::Force& force = world.ForceAt(forces.raids[index]);
        Assert::IsTrue(force.empire == GameLogic::RAIDER_EMPIRE && force.strengthPoints == raid.strengthPoints);
        Assert::IsTrue(force.home == forces.base && force.odds == raid.odds);
        const CommonLogic::Flight& flight = Planned(force.flight);
        Assert::IsTrue(flight.to == raid.target && flight.departure == raid.start);
        const SimTime arrival = flight.arrival;
        Assert::IsTrue(arrival >= SimTime::Start() && arrival < SimTime::Start() + SimDuration::Days(14) + SimDuration::Minutes(1));
        Assert::IsTrue(slots.insert(arrival.InMilliseconds() / SimDuration::Days(2).InMilliseconds()).second);

        // A raid that has yet to leave waits at the base.
        if (raid.start > SimTime::Start())
        {
          Assert::IsTrue(world.DockedAt(forces.raids[index], raid.start - SimDuration::Minutes(1)) == forces.base);
        }
      }
    }
  }

  // A raid that coasts burns for an hour at each end and is dark between, and reaches its target
  // within six weeks.
  TEST_METHOD(ACoastingRaidIsDarkBetweenItsBurns)
  {
    const std::uint64_t seed = SeedWith(RaidBehavior::Coast);
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(seed, STREAM);
    GameLogic::AddConvoys(desk);
    const GameLogic::RaidPlan plan = GameLogic::GenerateRaidPlan(desk, seed);
    const GameLogic::RaiderForces forces = GameLogic::ApplyRaidPlan(desk, plan);
    for (std::size_t index = 0; index < plan.raids.size(); ++index)
    {
      if (plan.raids[index].behavior != RaidBehavior::Coast)
      {
        continue;
      }
      const CommonLogic::Flight& flight = Planned(desk.universe.Truth().ForceAt(forces.raids[index]).flight);
      Assert::AreEqual(3'600.0, flight.burnSeconds, 1e-9);
      Assert::IsTrue(flight.coastSeconds > 0.0);
      Assert::IsTrue(flight.arrival - flight.departure <= SimDuration::Days(CommonLogic::COAST_LONGEST_FLIGHT_DAYS));
    }
  }

  // A raid on a convoy arrives where a convoy leaves or arrives, between one hour and a day before
  // the convoy is there.
  TEST_METHOD(ARaidOnAConvoyWaitsAtAnEndOfItsFlight)
  {
    const std::uint64_t seed = SeedWith(RaidBehavior::Convoy);
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(seed, STREAM);
    GameLogic::AddConvoys(desk);
    const GameLogic::RaidPlan plan = GameLogic::GenerateRaidPlan(desk, seed);
    const GameLogic::RaiderForces forces = GameLogic::ApplyRaidPlan(desk, plan);

    // Where and when section 12's convoys are met: V-7 and P-2 as they arrive, and Vesper's weekly
    // convoy as it leaves and as it arrives.
    std::vector<Meeting> meetings;
    for (const GameLogic::Convoy& convoy : desk.universe.Convoys())
    {
      meetings.push_back({convoy.to, convoy.arrival});
    }
    for (const GameLogic::ConvoyRoute& route : desk.universe.Routes())
    {
      for (SimTime sailing = route.next; sailing < SimTime::Start() + SimDuration::Days(14); sailing += SimDuration::Days(7))
      {
        meetings.push_back({route.pattern.from, sailing});
        const std::optional<CommonLogic::Flight> flight =
          CommonLogic::PlanFlight(desk.universe.System(), route.pattern.from, route.pattern.to, sailing, {route.pattern.thrustMilliG, {}});
        meetings.push_back({route.pattern.to, Planned(flight).arrival});
      }
    }

    std::size_t checked = 0;
    for (std::size_t index = 0; index < plan.raids.size(); ++index)
    {
      if (plan.raids[index].behavior != RaidBehavior::Convoy)
      {
        continue;
      }
      const CommonLogic::Flight& flight = Planned(desk.universe.Truth().ForceAt(forces.raids[index]).flight);
      bool met = false;
      for (const Meeting& meeting : meetings)
      {
        const SimDuration lead = meeting.time - flight.arrival;
        met = met || (meeting.body == flight.to && lead >= SimDuration::Minutes(59) && lead <= SimDuration::Hours(24));
      }
      Assert::IsTrue(met);
      ++checked;
    }
    Assert::IsTrue(checked > 0);
  }

  // The text of a raid-plan file (ADR-014): a seed line, a base line, and a line for each raid in
  // section 14's order of fields, its start before or after the run's.
  TEST_METHOD(APlanIsWrittenAsARaidPlanFile)
  {
    const GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RaidPlan plan;
    plan.seed = 7;
    plan.base = {620, 140, 3};
    plan.raids = {
      {SimTime::Start() - SimDuration::Days(17) - SimDuration::Minutes(605), 5, FARPOINT, RaidBehavior::Burn, 750,
       CommonLogic::AcceptedOdds::Evens},
      {SimTime::Start() + SimDuration::Minutes(42), 1, ASHFALL, RaidBehavior::Coast, 1'000, CommonLogic::AcceptedOdds::Any},
      {SimTime::Start() + SimDuration::Days(3) + SimDuration::Hours(5), 12, HALLA, RaidBehavior::Convoy, 100,
       CommonLogic::AcceptedOdds::ThreeToTwo},
      {SimTime::Start() + SimDuration::Days(10), 2, VESPER_WORKS, RaidBehavior::Low, 300, CommonLogic::AcceptedOdds::TwoToOne},
    };
    Assert::AreEqual("seed 7\n"
                     "base 0.620 AU, 140 deg, guard 3\n"
                     "raid -17d 10:05, 5, Farpoint, burn, 0.750 g, evens\n"
                     "raid +0d 00:42, 1, Ashfall, coast, 1.000 g, any\n"
                     "raid +3d 05:00, 12, Halla, convoy, 0.100 g, 3:2\n"
                     "raid +10d 00:00, 2, Vesper Works, low, 0.300 g, 2:1\n",
                     GameLogic::FormatRaidPlan(plan, desk.universe.System()).c_str());
  }
};

} // namespace GameLogicTests
