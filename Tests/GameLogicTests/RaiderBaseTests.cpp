#include "pch.h"

#include "FirstWeek.h"
#include "Flight.h"
#include "Governor.h"
#include "HostedRun.h"
#include "Ids.h"
#include "Module.h"
#include "PlaceView.h"
#include "RaidPlan.h"
#include "RaiderBases.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StageASave.h"
#include "StarSystem.h"
#include "StartingOutpost.h"
#include "Track.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "WeekBeforeTheBases.h"
#include "World.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::ModuleKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::FirstRecurringRaid;
using GameLogic::FirstWeekTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261222;
constexpr std::uint64_t STREAM = 4;

// A strike no guard of these tests stands against, whatever the die.
constexpr std::int32_t STRIKE_POINTS = 30;

constexpr SimDuration FORTNIGHT = SimDuration::Days(CommonLogic::RECURRING_RAID_INTERVAL_DAYS);
constexpr SimDuration FOLLOWS = SimDuration::Days(CommonLogic::RAIDER_BASE_FOLLOWS_DAYS);
constexpr CommonLogic::FlightProfile ONE_G{CommonLogic::MILLI_G_PER_G, std::nullopt};

/// What _value holds, which a test that goes on needs.
template <typename T> [[nodiscard]] T Need(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("Nothing where the test needs something.");
  }
  return *_value;
}

/// A first week whose raiders raid on until their base falls, whatever RAIDS_RECUR gives a new run.
[[nodiscard]] GameLogic::FirstWeek MakeWeek()
{
  GameLogic::FirstWeek week = MakeWeekBeforeTheBases(SEED, STREAM);
  if (!week.universe.KeepRaiderBases(week.raiders.base, true, FirstRecurringRaid()))
  {
    throw std::logic_error("The bases cannot be kept.");
  }
  return week;
}

[[nodiscard]] GameLogic::Universe SaveAndLoad(const GameLogic::Universe& _universe)
{
  const NeuronCore::SaveArchive written = _universe.Save();
  auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
  std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
  if (!loaded.has_value())
  {
    throw std::logic_error("A save this build wrote was refused.");
  }
  return std::move(*loaded);
}

[[nodiscard]] ForceId LastForce(const GameLogic::Universe& _universe)
{
  return ForceId{static_cast<std::uint16_t>(_universe.Truth().ForceCount() - 1)};
}

[[nodiscard]] BodyId Standing(const GameLogic::Universe& _universe)
{
  const std::optional<BodyId> base = _universe.KeptBases().Standing();
  if (!base.has_value())
  {
    throw std::logic_error("No base stands.");
  }
  return *base;
}

/// The strength of the raiders docked at _body now.
[[nodiscard]] std::int32_t RaidersAt(const GameLogic::Universe& _universe, BodyId _body)
{
  std::int32_t points = 0;
  for (const ForceId force : _universe.Truth().ForcesAt(_body, GameLogic::RAIDER_EMPIRE, _universe.Now()))
  {
    points += _universe.Truth().ForceAt(force).strengthPoints;
  }
  return points;
}

/// A force of STRIKE_POINTS leaves Veil now for the base that stands, at 1 g and at any odds; the run is
/// taken to a minute after it lands, and it turns for Veil again. Veil, so that nothing at Cradle changes.
/// The base has fallen then: a guard this weak never holds. When it fell.
SimTime StrikeTheBase(GameLogic::FirstWeek& _week)
{
  GameLogic::Universe& universe = _week.universe;
  const BodyId base = Standing(universe);
  const ForceId strike = universe.AddForce(GameLogic::PLAYER_EMPIRE, STRIKE_POINTS, _week.veil);
  if (!universe.SetAcceptedOdds(strike, CommonLogic::AcceptedOdds::Any) || !universe.Dispatch(strike, base, ONE_G))
  {
    throw std::logic_error("The strike could not leave.");
  }
  const SimTime lands = Need(universe.Truth().ForceAt(strike).flight).arrival;
  if (!universe.AdvanceTo(lands + SimDuration::Minutes(1)) || universe.KeptBases().Standing().has_value() ||
      !universe.Dispatch(strike, _week.veil, ONE_G))
  {
    throw std::logic_error("The strike did not take the base.");
  }
  return lands;
}

/// A guard at Cradle that no raid of these tests fights, so that the home is never besieged.
void HoldTheHome(GameLogic::FirstWeek& _week)
{
  static_cast<void>(_week.universe.AddForce(GameLogic::PLAYER_EMPIRE, STRIKE_POINTS, _week.cradle));
}

/// Where the group of _body is round what it orbits at _time, in degrees.
[[nodiscard]] double BearingDegrees(const CommonLogic::StarSystem& _system, CommonLogic::GroupId _group, SimTime _time)
{
  const CommonLogic::Vec2 position = _system.GroupAt(_group).orbit.PositionAt(_time.InSeconds());
  return std::atan2(position.y, position.x) * 180.0 / std::numbers::pi;
}

[[nodiscard]] double ApartDegrees(double _degrees, double _otherDegrees)
{
  return std::abs(std::remainder(_degrees - _otherDegrees, 360.0));
}

} // namespace

// The last part of D418, and D47's first stage: the raiders' base raids until it falls, and a base that
// falls is followed by a stronger one farther out.
TEST_CLASS(RaiderBaseTests)
{
public:
  // A home that holds is raided from day 38 at 10:00 and every fourteen days after: a new force of one
  // point each time, at 1 g to Cradle, whose home is the base. The guard is as it was.
  TEST_METHOD(AHomeThatHoldsIsRaidedEveryFortnightAndTheGuardStays)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    HoldTheHome(week);
    const std::size_t scripted = universe.Truth().ForceCount();
    Assert::IsTrue(universe.KeptBases().IsKept() && universe.KeptBases().Standing() == week.raiders.base);
    Assert::IsTrue(universe.AdvanceTo(FirstRecurringRaid() - SimDuration::Milliseconds(1)));
    Assert::AreEqual(scripted, universe.Truth().ForceCount(), L"Nothing more leaves before day 38");

    for (std::size_t raid = 0; raid < 3; ++raid)
    {
      const SimTime leaves =
        FirstRecurringRaid() + SimDuration::Days(static_cast<std::int64_t>(raid) * CommonLogic::RECURRING_RAID_INTERVAL_DAYS);
      Assert::IsTrue(universe.AdvanceTo(leaves - SimDuration::Milliseconds(1)));
      Assert::AreEqual(scripted + raid, universe.Truth().ForceCount());
      Assert::IsTrue(universe.AdvanceTo(leaves));
      Assert::AreEqual(scripted + raid + 1, universe.Truth().ForceCount(), L"One raid leaves at each of its moments");
      const GameLogic::Force& force = universe.Truth().ForceAt(LastForce(universe));
      Assert::IsTrue(force.empire == GameLogic::RAIDER_EMPIRE && force.home == week.raiders.base);
      Assert::AreEqual(CommonLogic::RECURRING_RAID_STRENGTH_POINTS, force.strengthPoints);
      Assert::IsTrue(force.odds == CommonLogic::DEFAULT_ACCEPTED_ODDS);
      Assert::IsTrue(force.flight.has_value() && force.flight->from == week.raiders.base && force.flight->to == week.cradle &&
                     force.flight->departure == leaves && force.flight->profile.thrustMilliG == CommonLogic::MILLI_G_PER_G &&
                     !force.flight->profile.burnEachEnd.has_value());
      Assert::AreEqual(CommonLogic::FIRST_WEEK_RAIDER_BASE_GUARD_POINTS, universe.Truth().ForceAt(week.raiders.guard).strengthPoints);
      Assert::IsTrue(universe.Truth().DockedAt(week.raiders.guard, leaves) == week.raiders.base);
      Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());
    }
    Assert::IsTrue(universe.KeptBases().Standing() == week.raiders.base);
    Assert::AreEqual(std::size_t{1}, universe.Truth().LoneBodies().size(), L"And no other base stands");
  }

  // D435: a home nobody answers for is sacked at day 47 and its output is stopped until day 54, so the raid
  // of day 52 stays in its base. It is raided every other time, four weeks apart, and never lost.
  TEST_METHOD(AHomeThatRecoversFromASackIsLeftAlone)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    const std::size_t scripted = week.raiders.raids.size() + 1;
    for (std::size_t round = 0; round < 3; ++round)
    {
      const SimTime leaves = FirstRecurringRaid() + SimDuration::Days(static_cast<std::int64_t>(round) * 28);
      Assert::IsTrue(universe.AdvanceTo(leaves));
      Assert::AreEqual(scripted + round + 1, universe.Truth().ForceCount(), L"A raid leaves");
      Assert::IsTrue(universe.AdvanceTo(leaves + FORTNIGHT));
      Assert::AreEqual(scripted + round + 1, universe.Truth().ForceCount(), L"The next stays in its base");
      Assert::IsTrue(universe.Truth().SettlementAt(week.start.settlement).OutputStoppedAt(universe.Now()));
      Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());
    }
    Assert::IsTrue(universe.Truth().SettlementAt(week.start.settlement).empire == GameLogic::PLAYER_EMPIRE);
  }

  // D435: a run kept while the bases did not raid raids on from the next of the moments, once, whether its
  // base stands or has fallen.
  TEST_METHOD(ARunKeptWithoutRaidsGainsThem)
  {
    GameLogic::FirstWeek week = MakeWeekBeforeTheBases(SEED, STREAM);
    GameLogic::Universe& universe = week.universe;
    Assert::IsFalse(universe.StartRaiderRaids(FirstRecurringRaid()), L"It keeps no bases");
    Assert::IsTrue(universe.KeepRaiderBases(week.raiders.base, true, std::nullopt));
    Assert::IsTrue(universe.AdvanceTo(FirstRecurringRaid() + SimDuration::Days(3)));
    const std::size_t forces = universe.Truth().ForceCount();
    universe = SaveAndLoad(universe);
    Assert::AreEqual(CommonLogic::RAIDS_RECUR, GameLogic::CarryIntoLaterBases(week));
    Assert::IsFalse(GameLogic::CarryIntoLaterBases(week), L"Once");
    universe = SaveAndLoad(universe);
    Assert::IsTrue(universe.AdvanceTo(FirstRecurringRaid() + FORTNIGHT - SimDuration::Milliseconds(1)));
    Assert::AreEqual(forces, universe.Truth().ForceCount(), L"The raid of day 38 is not flown");
    Assert::IsTrue(universe.AdvanceTo(FirstRecurringRaid() + FORTNIGHT));
    Assert::AreEqual(forces + 1, universe.Truth().ForceCount());

    GameLogic::FirstWeek fallen = MakeWeekBeforeTheBases(SEED, STREAM);
    Assert::IsTrue(fallen.universe.KeepRaiderBases(fallen.raiders.base, true, std::nullopt));
    Assert::IsTrue(fallen.universe.AdvanceTo(FirstWeekTime(25, 12)));
    const SimTime fell = StrikeTheBase(fallen);
    Assert::IsTrue(fallen.universe.StartRaiderRaids(FirstRecurringRaid()));
    fallen.universe = SaveAndLoad(fallen.universe);
    Assert::IsTrue(fallen.universe.AdvanceTo(fell + FOLLOWS + FORTNIGHT - SimDuration::Milliseconds(1)));
    const std::size_t before = fallen.universe.Truth().ForceCount();
    Assert::IsTrue(fallen.universe.AdvanceTo(fell + FOLLOWS + FORTNIGHT));
    Assert::AreEqual(before + 1, fallen.universe.Truth().ForceCount(), L"The base that follows raids");
  }

  // The raid lays siege to a home left open. Defences 1 alone destroy it and are spent (D136), so they
  // hold one raid. A guard ship behind Defences 1 holds it too and is not lost; whether the raid turns
  // back or fights, and so whether the Defences are spent, follows how it counts the guard.
  TEST_METHOD(ADefendedHomeHoldsTheRaid)
  {
    const auto besieged = [](const GameLogic::FirstWeek& _week)
    { return _week.universe.Truth().SettlementAt(_week.start.settlement).siegeSince.has_value(); };
    const SimTime before = FirstRecurringRaid() - SimDuration::Days(2);
    const SimTime landed = FirstRecurringRaid() + SimDuration::Days(3);

    GameLogic::FirstWeek open = MakeWeek();
    Assert::IsTrue(open.universe.AdvanceTo(landed));
    Assert::IsTrue(besieged(open), L"An open home is besieged");

    GameLogic::FirstWeek walled = MakeWeek();
    Assert::IsTrue(walled.universe.AdvanceTo(before));
    Assert::IsTrue(walled.universe.ScheduleDelivery(walled.start.materials, before, 100 * CommonLogic::TENTHS_PER_UNIT));
    Assert::IsTrue(walled.universe.AdvanceTo(before + SimDuration::Minutes(1)));
    Assert::AreEqual(1, walled.universe.OrderBuild(walled.start.outpost, ModuleKind::Defenses).value_or(0));
    Assert::IsTrue(walled.universe.AdvanceTo(landed));
    const ForceId raid = LastForce(walled.universe);
    Assert::IsFalse(besieged(walled));
    Assert::AreEqual(0, walled.universe.Truth().ForceAt(raid).strengthPoints, L"The walls destroy it");
    Assert::AreEqual(0, walled.universe.Outposts()[walled.start.outpost].Level(ModuleKind::Defenses), L"And are spent");

    GameLogic::FirstWeek guarded = MakeWeek();
    Assert::IsTrue(guarded.universe.AdvanceTo(before));
    Assert::IsTrue(guarded.universe.ScheduleDelivery(guarded.start.materials, before, 100 * CommonLogic::TENTHS_PER_UNIT));
    Assert::IsTrue(guarded.universe.AdvanceTo(before + SimDuration::Minutes(1)));
    Assert::AreEqual(1, guarded.universe.OrderBuild(guarded.start.outpost, ModuleKind::Defenses).value_or(0));
    const ForceId guard = guarded.universe.AddForce(GameLogic::PLAYER_EMPIRE, 1, guarded.cradle);
    Assert::IsTrue(guarded.universe.AdvanceTo(landed));
    Assert::IsFalse(besieged(guarded));
    Assert::AreEqual(1, guarded.universe.Truth().ForceAt(guard).strengthPoints);
    Assert::IsFalse(guarded.universe.Truth().ForceAt(guard).inside);
    Assert::IsTrue(guarded.universe.Truth().DockedAt(LastForce(guarded.universe), landed) != guarded.cradle,
                   L"No raider lies before Cradle");
  }

  // D444: the raiders that have come and gone raise no alert again. Three fortnights of raids on, no contact
  // stands inbound to Cradle but one the raid of the day may be; before the rule, the day-3 scout's and the
  // week-2 raiders' old lines each brought them back as inbound for days at a time.
  TEST_METHOD(RaidersLongGoneRaiseNoAlert)
  {
    GameLogic::FirstWeek week = MakeWeek();
    HoldTheHome(week);
    GameLogic::Universe& universe = week.universe;
    const SimTime end = FirstRecurringRaid() + FORTNIGHT + FORTNIGHT + FORTNIGHT;
    for (SimTime at = FirstRecurringRaid(); at < end; at = at + SimDuration::Hours(6))
    {
      Assert::IsTrue(universe.AdvanceTo(at));
      const CommonLogic::PlaceView& view = universe.Truth().PlaceAt(week.start.region).view;
      const GameLogic::Governor* governor = universe.GovernorOf(week.start.region);
      Assert::IsNotNull(governor);
      for (const CommonLogic::Situation& situation : governor->Situations())
      {
        if (situation.about.kind != CommonLogic::SituationKind::UnknownContactInbound || situation.ended.has_value())
        {
          continue;
        }
        const CommonLogic::Track* track = view.Find(Need(situation.contact));
        Assert::IsNotNull(track);
        Assert::IsTrue(track->Current().report.lightLeft + FORTNIGHT >= at, L"An alert on raiders a fortnight unseen");
      }
    }
  }

  // A fight that destroys the raiders at their base fells it. Nothing is launched while none stands; the
  // next stands fourteen days after the fall: a lone retrograde moon of Hollin at 0.65 AU, apart from the
  // first and from Marrow, with a region, a sensor and a guard of 4. Its raids are of 2, from fourteen
  // days after it stands.
  TEST_METHOD(AfterTheFallNothingLaunchesAndTheSecondBaseStandsAFortnightLater)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    HoldTheHome(week);
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(25, 12)));
    const SimTime fell = StrikeTheBase(week);
    Assert::AreEqual(0, universe.Truth().ForceAt(week.raiders.guard).strengthPoints);
    Assert::AreEqual(0, RaidersAt(universe, week.raiders.base));
    const std::size_t forces = universe.Truth().ForceCount();
    const std::size_t places = universe.Truth().PlaceCount();
    const std::size_t sensors = universe.Truth().SensorCount();

    // Day 38 passes with no raid, and no base stands a millisecond before its day.
    Assert::IsTrue(fell < FirstRecurringRaid() && fell + FOLLOWS > FirstRecurringRaid());
    Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS - SimDuration::Milliseconds(1)));
    Assert::AreEqual(forces, universe.Truth().ForceCount());
    Assert::IsFalse(universe.KeptBases().Standing().has_value());
    Assert::AreEqual(std::size_t{1}, universe.Truth().LoneBodies().size());

    Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS));
    const BodyId second = Standing(universe);
    Assert::AreEqual(static_cast<int>(week.raiders.base.index) + 1, static_cast<int>(second.index), L"The next body of the system");
    const CommonLogic::StarSystem& system = universe.System();
    const CommonLogic::GroupId group = system.BodyAt(second).group;
    const CommonLogic::BoundGroup& moon = system.GroupAt(group);
    Assert::IsTrue(moon.parent == system.FindGroup("Hollin"));
    Assert::AreEqual(CommonLogic::SECOND_RAIDER_BASE_FROM_HOLLIN_AU * CommonLogic::METERS_PER_AU, moon.orbit.radiusMeters, 1.0);
    Assert::IsTrue(moon.orbit.periodSeconds < 0.0, L"Retrograde");
    const double bearing = BearingDegrees(system, group, universe.Now());
    Assert::IsTrue(ApartDegrees(bearing, BearingDegrees(system, system.BodyAt(week.raiders.base).group, universe.Now())) >=
                       CommonLogic::RAIDER_BASE_APART_DEGREES - 0.001 &&
                     ApartDegrees(bearing, BearingDegrees(system, Need(system.FindGroup("Marrow")), universe.Now())) >=
                       CommonLogic::RAIDER_BASE_APART_DEGREES - 0.001,
                   L"Well apart from the first base and from Marrow");

    Assert::AreEqual(places + 1, universe.Truth().PlaceCount());
    Assert::AreEqual(sensors + 1, universe.Truth().SensorCount());
    const GameLogic::Place& region = universe.Truth().PlaceAt(CommonLogic::PlaceId{static_cast<std::uint16_t>(places)});
    Assert::IsTrue(region.kind == GameLogic::PlaceKind::Region && region.empire == GameLogic::RAIDER_EMPIRE && region.body == second);
    Assert::AreEqual(forces + 2, universe.Truth().ForceCount(), L"Its guard, and those that leave for the base that fell");
    const GameLogic::Force& scavengers = universe.Truth().ForceAt(LastForce(universe));
    Assert::AreEqual(CommonLogic::RAIDER_BASE_SCAVENGER_POINTS, scavengers.strengthPoints);
    Assert::IsTrue(scavengers.home == second && scavengers.flight.has_value() && scavengers.flight->from == second &&
                   scavengers.flight->to == week.raiders.base && scavengers.flight->departure == universe.Now());
    const std::int32_t guard = CommonLogic::FIRST_WEEK_RAIDER_BASE_GUARD_POINTS + CommonLogic::RAIDER_BASE_GUARD_STEP_POINTS;
    Assert::AreEqual(4, guard);
    Assert::AreEqual(guard, RaidersAt(universe, second));
    Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());

    // Its first raid.
    Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS + FORTNIGHT - SimDuration::Milliseconds(1)));
    Assert::AreEqual(forces + 2, universe.Truth().ForceCount());
    const std::int32_t held = guard + CommonLogic::RAIDER_BASE_SCAVENGER_POINTS;
    Assert::AreEqual(held, RaidersAt(universe, second), L"Those that left for the old base are back");
    Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS + FORTNIGHT));
    Assert::AreEqual(forces + 3, universe.Truth().ForceCount());
    const GameLogic::Force& raid = universe.Truth().ForceAt(LastForce(universe));
    Assert::AreEqual(2, raid.strengthPoints);
    Assert::IsTrue(raid.home == second && raid.flight.has_value() && raid.flight->from == second && raid.flight->to == week.cradle);
    Assert::AreEqual(held, RaidersAt(universe, second), L"Its guard stays");
    Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS + FORTNIGHT + FORTNIGHT));
    Assert::AreEqual(forces + 4, universe.Truth().ForceCount(), L"And every fourteen days after");
  }

  // Raiders away when the base falls come home to the old body. When the next base stands it is their
  // home: those waiting at the old body fly to it, and one that lands at the old body later flies on.
  TEST_METHOD(RaidersThatWereAwayMoveToTheNextBase)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    const BodyId first = week.raiders.base;
    // The raid of day 38 lies before Cradle until day 47; the strike lands in between.
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(44, 12)));
    const ForceId away = LastForce(universe);
    Assert::IsTrue(universe.Truth().DockedAt(away, universe.Now()) == week.cradle);
    const SimTime fell = StrikeTheBase(week);
    const ForceId atMarrow = week.raiders.raids.at(GameLogic::FIRST_WEEK_COLONY_RAID);
    Assert::IsTrue(universe.Truth().DockedAt(atMarrow, universe.Now()) == week.marrow);

    // It sacks Cradle and comes home to the body that was its base.
    Assert::IsTrue(universe.AdvanceTo(fell + SimDuration::Days(7)));
    Assert::IsTrue(universe.Truth().DockedAt(away, universe.Now()) == first && universe.Truth().ForceAt(away).home == first);
    Assert::IsTrue(universe.Truth().ForceAt(away).cargoMaterialsTenths > 0);

    Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS));
    const BodyId second = Standing(universe);
    for (const ForceId raider : {away, atMarrow})
    {
      Assert::IsTrue(universe.Truth().ForceAt(raider).home == second, L"The next base is its home");
    }
    const CommonLogic::Flight flight = Need(universe.Truth().ForceAt(away).flight);
    Assert::IsTrue(flight.from == first && flight.to == second && flight.departure == universe.Now());
    Assert::IsTrue(universe.Truth().DockedAt(atMarrow, universe.Now()) == week.marrow, L"One that waits elsewhere stays there");
    const SimTime lands = flight.arrival;

    // One sent to the old body lands there, and flies on.
    Assert::IsTrue(universe.Dispatch(atMarrow, first, ONE_G));
    const SimTime atTheOldBody = Need(universe.Truth().ForceAt(atMarrow).flight).arrival;
    Assert::IsTrue(universe.AdvanceTo(atTheOldBody));
    const CommonLogic::Flight on = Need(universe.Truth().ForceAt(atMarrow).flight);
    Assert::IsTrue(on.from == first && on.to == second && on.departure == atTheOldBody);
    Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());

    Assert::IsTrue(universe.AdvanceTo(std::max(lands, on.arrival) + SimDuration::Minutes(1)));
    const std::int32_t guard = CommonLogic::FIRST_WEEK_RAIDER_BASE_GUARD_POINTS + CommonLogic::RAIDER_BASE_GUARD_STEP_POINTS;
    Assert::AreEqual(guard + 2, RaidersAt(universe, second), L"Both are docked at the next base");
    Assert::IsTrue(universe.Truth().ForceAt(away).cargoMaterialsTenths > 0, L"With what was stolen");
    Assert::AreEqual(0, RaidersAt(universe, first));
  }

  // The next base is found as the first was, with raids that recur or without: the light of its first flight, to
  // the base that fell, says where it is, a survey ship tells
  // its guard and is lost, and a strike that destroys the guard fells it, which starts the wait for a third.
  TEST_METHOD(TheSecondBaseIsTracedSurveyedAndStruck)
  {
    GameLogic::FirstWeek week = MakeWeekBeforeTheBases(SEED, STREAM);
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.KeepRaiderBases(week.raiders.base, true, std::nullopt));
    Assert::IsTrue(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(1)));
    Assert::IsTrue(universe.OrderBuild(week.start.outpost, ModuleKind::Shipyard, 3).has_value());
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(3, 0)));
    Assert::IsTrue(universe.OrderShip(week.start.outpost, CommonLogic::ShipKind::Survey).has_value());
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(25, 12)));
    const SimTime stands = StrikeTheBase(week) + FOLLOWS;

    Assert::IsTrue(universe.AdvanceTo(stands));
    const BodyId second = Standing(universe);
    Assert::IsTrue(universe.View(week.seat).FindRaidSource(week.raiders.base) != nullptr);
    Assert::IsTrue(universe.View(week.seat).FindRaidSource(second) == nullptr, L"Nothing says where it is before the light of it");
    const ForceId scavengers = LastForce(universe);

    Assert::IsTrue(universe.AdvanceTo(stands + SimDuration::Minutes(20)));
    const CommonLogic::RaidSourceReading* source = universe.View(week.seat).FindRaidSource(second);
    Assert::IsTrue(source != nullptr && universe.View(week.seat).RaidSources().size() == 2);
    if (source == nullptr)
    {
      return;
    }
    const CommonLogic::BoundGroup& truth = universe.System().GroupAt(universe.System().BodyAt(second).group);
    Assert::IsTrue(source->report.contact == scavengers && source->report.parent == truth.parent);
    Assert::AreEqual(truth.orbit.radiusMeters, source->report.orbit.radiusMeters);
    Assert::AreEqual(truth.orbit.periodSeconds, source->report.orbit.periodSeconds);
    Assert::AreEqual(truth.orbit.phaseAtStartRadians, source->report.orbit.phaseAtStartRadians);
    Assert::IsTrue(universe.View(week.seat).FindRaidSource(week.raiders.base)->report.contact != scavengers, L"The first is as it was");

    const auto lands = universe.SendShip(0, second, CommonLogic::ShipErrand::Survey);
    Assert::IsTrue(lands.has_value());
    if (!lands.has_value())
    {
      return;
    }
    Assert::IsTrue(universe.AdvanceTo(*lands + SimDuration::Minutes(10)));
    const CommonLogic::SurveyReading* survey = universe.View(week.seat).FindSurvey(second);
    Assert::IsTrue(survey != nullptr);
    // The guard: those that left for the old base are not back yet.
    Assert::AreEqual(4, survey != nullptr ? survey->report.guardPoints.value_or(0) : 0);
    Assert::IsTrue(universe.IsShipLost(0));
    Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());

    static_cast<void>(StrikeTheBase(week));
    Assert::AreEqual(0, RaidersAt(universe, second));
    Assert::AreEqual(std::size_t{2}, universe.Truth().LoneBodies().size(), L"The third does not stand yet");
  }

  // A second fall leads to a third base, at 0.8 AU with a guard of 6 and raids of 3; and a third to a
  // fourth at the same distance, apart from it, with a guard of 8. Each starts as far from the earlier
  // ones as there is room for: 60 degrees while two moons are there, and by 5 degrees less as they fill.
  TEST_METHOD(ASecondFallLeadsToAThirdBaseAndSoOn)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(25, 12)));
    std::vector<BodyId> bases{week.raiders.base};
    for (const std::int32_t ordinal : {2, 3, 4})
    {
      const SimTime stands = StrikeTheBase(week) + FOLLOWS;
      Assert::IsTrue(universe.AdvanceTo(stands));
      const BodyId base = Standing(universe);
      Assert::IsTrue(universe.Truth().LoneBodies().back() == base && universe.Truth().LoneBodies().size() == bases.size() + 1);
      const CommonLogic::StarSystem& system = universe.System();
      const CommonLogic::BoundGroup& moon = system.GroupAt(system.BodyAt(base).group);
      const double au = ordinal == 2 ? CommonLogic::SECOND_RAIDER_BASE_FROM_HOLLIN_AU : CommonLogic::LATER_RAIDER_BASE_FROM_HOLLIN_AU;
      Assert::AreEqual(au * CommonLogic::METERS_PER_AU, moon.orbit.radiusMeters, 1.0);
      Assert::IsTrue(moon.orbit.periodSeconds < 0.0 && moon.parent == system.FindGroup("Hollin"));
      const double apart = ordinal == 2 ? CommonLogic::RAIDER_BASE_APART_DEGREES : ordinal == 3 ? 55.0 : 40.0;
      for (const BodyId earlier : bases)
      {
        Assert::IsTrue(ApartDegrees(BearingDegrees(system, system.BodyAt(base).group, stands),
                                    BearingDegrees(system, system.BodyAt(earlier).group, stands)) >= apart - 0.001);
      }
      Assert::AreEqual(2 * ordinal, RaidersAt(universe, base), L"Its guard");
      bases.push_back(base);

      Assert::IsTrue(universe.AdvanceTo(stands + FORTNIGHT));
      const GameLogic::Force& raid = universe.Truth().ForceAt(LastForce(universe));
      Assert::AreEqual(ordinal, raid.strengthPoints, L"Its raid");
      Assert::IsTrue(raid.home == base && raid.flight.has_value() && raid.flight->to == week.cradle);
      Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());
    }
    Assert::IsTrue(CommonLogic::LATER_RAIDER_BASE_FROM_HOLLIN_AU < 0.82, L"Inside where a retrograde moon stays bound");
  }

  // A run saved and loaded in each of the waits ends as one never saved: before the first raid, between
  // raids, after the fall, as the raiders fly to the next base, and before and after its first raid.
  TEST_METHOD(ARunSavedInEachWaitEndsAsOneNeverSaved)
  {
    const auto play = [](bool _saved)
    {
      GameLogic::FirstWeek week = MakeWeek();
      GameLogic::Universe& universe = week.universe;
      const auto reach = [&](SimTime _time)
      {
        Assert::IsTrue(universe.AdvanceTo(_time));
        if (_saved)
        {
          universe = SaveAndLoad(universe);
        }
      };
      reach(FirstWeekTime(30, 0));
      reach(FirstWeekTime(44, 12));
      const SimTime fell = StrikeTheBase(week);
      reach(fell + SimDuration::Days(1));
      reach(fell + SimDuration::Days(8));
      reach(fell + FOLLOWS + SimDuration::Hours(1));
      reach(fell + FOLLOWS + SimDuration::Days(10));
      reach(fell + FOLLOWS + FORTNIGHT + SimDuration::Days(1));
      Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS + FORTNIGHT + FORTNIGHT + SimDuration::Days(1)));
      return universe.StateHash();
    };
    Assert::AreEqual(play(false), play(true));
  }

  // A save from before the bases were kept holds none of their bytes and loads as it did. Taken up after
  // day 38, its base raids from the next of its moments, with none of those it missed.
  TEST_METHOD(ASaveFromBeforeTheBasesRaidsFromTheNextMoment)
  {
    GameLogic::FirstWeek week = MakeWeekBeforeTheBases(SEED, STREAM);
    const SimTime saved = FirstRecurringRaid() + FORTNIGHT + SimDuration::Days(3);
    Assert::IsTrue(week.universe.AdvanceTo(saved));
    const std::size_t forces = week.universe.Truth().ForceCount();
    Assert::AreEqual(week.raiders.raids.size() + 1, forces, L"A build from before them raids no more");
    const std::vector<std::byte> bytes = week.universe.Save().Bytes();
    week.universe = SaveAndLoad(week.universe);
    Assert::IsFalse(week.universe.KeptBases().IsKept());
    Assert::IsTrue(week.universe.Save().Bytes() == bytes, L"It saves to its own bytes");

    Assert::IsTrue(week.universe.KeepRaiderBases(week.raiders.base, true, FirstRecurringRaid()));
    Assert::IsFalse(GameLogic::CarryIntoLaterBases(week), L"Once");
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.KeptBases().Standing() == week.raiders.base);
    Assert::AreEqual(forces, universe.Truth().ForceCount(), L"The raids of days 38 and 52 are not flown");
    Assert::IsTrue(universe.Save().Bytes().size() > bytes.size());
    universe = SaveAndLoad(universe);
    Assert::IsTrue(universe.KeptBases().Standing() == week.raiders.base);

    const SimTime next = FirstRecurringRaid() + FORTNIGHT + FORTNIGHT;
    Assert::IsTrue(universe.AdvanceTo(next - SimDuration::Milliseconds(1)));
    Assert::AreEqual(forces, universe.Truth().ForceCount());
    Assert::IsTrue(universe.AdvanceTo(next));
    Assert::AreEqual(forces + 1, universe.Truth().ForceCount());
    Assert::IsTrue(Need(universe.Truth().ForceAt(LastForce(universe)).flight).departure == next);
  }

  // D430: what the raiders kept count of is read in their base as it falls, and in no base that falls later.
  TEST_METHOD(TheFirstBaseToFallLeavesItsTallies)
  {
    GameLogic::FirstWeek week = MakeWeek();
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(GameLogic::CarryIntoDiscoveries(week));
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(25, 12)));
    Assert::IsFalse(universe.KeptSites().IsObserved(CommonLogic::DiscoveryRecord::Tally));
    const SimTime fell = StrikeTheBase(week);
    Assert::IsTrue(universe.KeptSites().IsObserved(CommonLogic::DiscoveryRecord::Tally));
    Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());
    Assert::IsTrue(universe.AdvanceTo(fell + SimDuration::Hours(1)));
    const CommonLogic::DiscoveryReading* tally = universe.View(week.seat).FindDiscovery(CommonLogic::DiscoveryRecord::Tally);
    Assert::IsTrue(tally != nullptr &&
                   tally->report == CommonLogic::DiscoveryReport{CommonLogic::DiscoveryRecord::Tally, week.raiders.base, fell} &&
                   tally->received > fell);
    Assert::IsTrue(universe.AdvanceTo(fell + FOLLOWS + SimDuration::Minutes(1)));
    static_cast<void>(StrikeTheBase(week));
    Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));
    const CommonLogic::DiscoveryReading* still = universe.View(week.seat).FindDiscovery(CommonLogic::DiscoveryRecord::Tally);
    Assert::IsTrue(still != nullptr && still->report.observed == fell);
  }

  // Such a save whose base a strike has emptied already: the next base stands fourteen days after it is
  // taken up.
  TEST_METHOD(ASaveFromBeforeTheBasesWhoseBaseFellGainsTheNextBase)
  {
    GameLogic::FirstWeek week = MakeWeekBeforeTheBases(SEED, STREAM);
    Assert::IsTrue(week.universe.AdvanceTo(FirstWeekTime(25, 12)));
    const ForceId strike = week.universe.AddForce(GameLogic::PLAYER_EMPIRE, STRIKE_POINTS, week.veil);
    Assert::IsTrue(week.universe.SetAcceptedOdds(strike, CommonLogic::AcceptedOdds::Any) &&
                   week.universe.Dispatch(strike, week.raiders.base, ONE_G));
    Assert::IsTrue(week.universe.AdvanceTo(FirstWeekTime(30, 0)));
    Assert::AreEqual(0, week.universe.Truth().ForceAt(week.raiders.guard).strengthPoints);
    week.universe = SaveAndLoad(week.universe);

    Assert::IsTrue(GameLogic::CarryIntoLaterBases(week));
    GameLogic::Universe& universe = week.universe;
    const SimTime taken = universe.Now();
    // The tallies of the base that fell are read as the run is taken up, once.
    Assert::IsTrue(GameLogic::CarryIntoDiscoveries(week) && !GameLogic::CarryIntoDiscoveries(week));
    Assert::IsTrue(universe.KeptSites().IsObserved(CommonLogic::DiscoveryRecord::Tally));
    Assert::IsFalse(universe.KeptBases().Standing().has_value());
    universe = SaveAndLoad(universe);
    Assert::IsTrue(universe.KeptBases().IsKept() && !universe.KeptBases().Standing().has_value());
    Assert::IsTrue(universe.AdvanceTo(taken + FOLLOWS));
    Assert::IsTrue(Standing(universe) != week.raiders.base);
    Assert::AreEqual(CommonLogic::SECOND_RAIDER_BASE_FROM_HOLLIN_AU * CommonLogic::METERS_PER_AU,
                     universe.System().GroupAt(universe.System().BodyAt(Standing(universe)).group).orbit.radiusMeters, 1.0);
  }

  // A new run, and stage A's save of day 7 carried by the hosted run, keep the bases, and raid on only where
  // RAIDS_RECUR says so.
  TEST_METHOD(AStageASaveCarriedByTheRunGainsTheBases)
  {
    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    std::vector<std::byte> stageA;
    stageA.reserve(STAGE_A_SAVE.size());
    for (const std::uint8_t value : STAGE_A_SAVE)
    {
      stageA.push_back(static_cast<std::byte>(value));
    }
    Assert::IsTrue(run.Restore(stageA, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    const auto held = [&run]
    {
      auto reader = NeuronCore::SaveArchive::ForReading(run.SaveBytes());
      std::optional<GameLogic::Universe> universe = GameLogic::Universe::Load(reader);
      if (!universe.has_value())
      {
        throw std::logic_error("The run's own save was refused.");
      }
      return std::move(*universe);
    };
    const GameLogic::Universe carried = held();
    Assert::IsTrue(carried.KeptBases().IsKept() && carried.KeptBases().Standing() == carried.Truth().LoneBodies().front());
    const std::size_t forces = carried.Truth().ForceCount();
    Assert::IsTrue(carried.KeptBases().RaidsRecur() == CommonLogic::RAIDS_RECUR);
    run.CatchUp(FirstRecurringRaid());
    Assert::AreEqual(forces + (CommonLogic::RAIDS_RECUR ? 1 : 0), held().Truth().ForceCount());
    const GameLogic::FirstWeek made = GameLogic::MakeFirstWeek(SEED, STREAM);
    Assert::IsTrue(made.universe.KeptBases().Standing() == made.raiders.base);
    Assert::IsTrue(made.universe.KeptBases().RaidsRecur() == CommonLogic::RAIDS_RECUR);
  }

  // The Ruler's Desk keeps no bases (D86): its save has none of their bytes, and nothing of theirs is due.
  TEST_METHOD(TheRulersDeskKeepsNoBases)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const GameLogic::RaiderForces raiders = GameLogic::ApplyRaidPlan(desk, GameLogic::GenerateRaidPlan(desk, SEED));
    Assert::IsTrue(raiders.base.index + std::size_t{1} == desk.universe.System().BodyCount(), L"Its base is a body added to Arden");
    Assert::IsFalse(desk.universe.KeptBases().IsKept());
    Assert::IsTrue(desk.universe.Truth().LoneBodies().empty());
    Assert::IsFalse(SaveAndLoad(desk.universe).KeptBases().IsKept());
  }
};

} // namespace GameLogicTests
