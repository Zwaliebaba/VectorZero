#include "pch.h"

#include "FirstWeek.h"

#include "Units.h"
#include "Valen.h"

#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace GameLogic
{

namespace
{

using CommonLogic::BodyId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

constexpr double MILLI_PER_UNIT = 1'000.0;

[[nodiscard]] BodyId Body(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Valen has no such body");
  }
  return *body;
}

[[nodiscard]] CommonLogic::GroupId Hollin(const CommonLogic::StarSystem& _system)
{
  const std::optional<CommonLogic::GroupId> hollin = _system.FindGroup("Hollin");
  if (!hollin.has_value())
  {
    throw std::logic_error("Valen has no Hollin");
  }
  return *hollin;
}

// The base is a distant moon of Hollin (D193): a retrograde circle round its centre, at the
// placement's distance, starting at its bearing.
[[nodiscard]] CommonLogic::Orbit FirstWeekBaseOrbit(const RaiderBasePlacement& _placement)
{
  constexpr double DEGREES_PER_TURN = 360.0;
  return CommonLogic::Orbit::Circular(_placement.distanceMilliAu * CommonLogic::METERS_PER_AU / MILLI_PER_UNIT,
                                      CommonLogic::HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED,
                                      _placement.bearingDegrees * 2.0 * std::numbers::pi / DEGREES_PER_TURN, true);
}

} // namespace

RaidPlan FirstWeekRaidPlan(const CommonLogic::StarSystem& _system, std::uint64_t _seed)
{
  RaidPlan plan;
  plan.seed = _seed;
  plan.base.distanceMilliAu = static_cast<std::int32_t>(std::lround(CommonLogic::RAIDER_BASE_FROM_HOLLIN_AU * MILLI_PER_UNIT));
  plan.base.bearingDegrees = FIRST_WEEK_RAIDER_BASE_BEARING_DEGREES;
  plan.base.guardPoints = CommonLogic::FIRST_WEEK_RAIDER_BASE_GUARD_POINTS;

  // Both burn hard all the way, so Command's own 1 AU hard-burn reach sees each as it leaves (3.1),
  // and both fight by the accepted odds every force starts with (D19).
  const BodyId cradle = Body(_system, "Cradle");
  const auto raid = [&](std::int64_t _day, std::int64_t _hour, std::int32_t _points)
  {
    Raid made;
    made.start = FirstWeekTime(_day, _hour);
    made.strengthPoints = _points;
    made.target = cradle;
    made.behavior = RaidBehavior::Burn;
    made.thrustMilliG = CommonLogic::MILLI_G_PER_G;
    made.odds = CommonLogic::DEFAULT_ACCEPTED_ODDS;
    return made;
  };
  plan.raids.push_back(raid(CommonLogic::SCOUT_LAUNCH_DAY, CommonLogic::SCOUT_LAUNCH_HOUR, CommonLogic::SCOUT_STRENGTH_POINTS));
  plan.raids.push_back(
    raid(CommonLogic::WEEK_TWO_RAID_LAUNCH_DAY, CommonLogic::WEEK_TWO_RAID_LAUNCH_HOUR, CommonLogic::WEEK_TWO_RAID_STRENGTH_POINTS));
  Raid onColony = raid(CommonLogic::COLONY_RAID_LAUNCH_DAY, CommonLogic::COLONY_RAID_LAUNCH_HOUR, CommonLogic::COLONY_RAID_STRENGTH_POINTS);
  onColony.target = Body(_system, "Marrow");
  plan.raids.push_back(onColony);
  return plan;
}

RaiderForces ApplyFirstWeekRaids(Universe& _universe, const RaidPlan& _plan)
{
  return ApplyRaidPlan(_universe, _plan, FirstWeekBaseOrbit(_plan.base), Hollin(_universe.System()));
}

bool CarryIntoStageB(FirstWeek& _week, std::uint64_t _seed)
{
  Universe& universe = _week.universe;
  const Raid raid = FirstWeekRaidPlan(universe.System(), _seed).raids.at(FIRST_WEEK_COLONY_RAID);
  if (raid.start <= universe.Now() || _week.raiders.raids.size() <= FIRST_WEEK_COLONY_RAID)
  {
    return false;
  }
  const std::optional<CommonLogic::ForceId> force = FlyRaid(universe, _week.raiders.base, raid);
  if (!force.has_value())
  {
    return false;
  }
  _week.raiders.raids[FIRST_WEEK_COLONY_RAID] = *force;
  return true;
}

namespace
{

/// When a run of this build has its first recurring raid, if it has any.
[[nodiscard]] constexpr std::optional<SimTime> RaidsFrom() noexcept
{
  return CommonLogic::RAIDS_RECUR ? std::optional<SimTime>{FirstRecurringRaid()} : std::nullopt;
}

} // namespace

bool CarryIntoLaterBases(FirstWeek& _week)
{
  Universe& universe = _week.universe;
  if (universe.KeptBases().IsKept())
  {
    // Kept before the owner chose that they raid on.
    const std::optional<SimTime> raids = RaidsFrom();
    return raids.has_value() && universe.StartRaiderRaids(*raids);
  }
  const World& world = universe.Truth();
  // The guard never leaves its base, so it is destroyed only where the base fell.
  const bool stands = _week.raiders.guard.index < world.ForceCount() && world.ForceAt(_week.raiders.guard).strengthPoints > 0;
  return universe.KeepRaiderBases(_week.raiders.base, stands, RaidsFrom());
}

bool CarryIntoDiscoveries(FirstWeek& _week)
{
  Universe& universe = _week.universe;
  const bool sites = !universe.KeptSites().IsKept() && universe.KeepDiscoverySites(PLAYER_EMPIRE, _week.cradle, _week.veil);
  const bool pad = !universe.KeptSites().PadBody().has_value() && universe.KeepDiscoveryPad(_week.marrow);
  // The guard never leaves its base, so it is destroyed only where the base fell.
  const World& world = universe.Truth();
  const bool fell = _week.raiders.guard.index < world.ForceCount() && world.ForceAt(_week.raiders.guard).strengthPoints <= 0;
  const bool door = !universe.KeptSites().DoorBody().has_value() &&
                    universe.KeepDiscoveryDoor(_week.tessalyReach, fell ? std::optional{_week.raiders.base} : std::nullopt);
  const bool oldWar = !universe.KeptSites().KeepsOldWar() && universe.KeepDiscoveryOldWar(universe.System().FindBody("Splint"));
  return sites || pad || door || oldWar;
}

bool CarryIntoChronicle(FirstWeek& _week)
{
  return _week.universe.KeepChronicle(_week.seat);
}

FirstWeek MakeFirstWeek(std::uint64_t _seed, std::uint64_t _stream, std::int32_t _delayScaleHundredths, CommonLogic::SystemKind _system)
{
  FirstWeek week{Universe(_system, _seed, _stream, _delayScaleHundredths)};
  Universe& universe = week.universe;
  const CommonLogic::StarSystem& valen = universe.System();
  week.cradle = Body(valen, "Cradle");
  week.veil = Body(valen, "Veil");
  week.marrow = Body(valen, "Marrow");
  week.tessalyReach = Body(valen, "Tessaly Reach");

  // The seat first, at Cradle: the ruler is at the home base, and nothing the player holds is far
  // away. Placed before the outpost, it hears the outpost's first report (ADR-034).
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(PLAYER_EMPIRE, week.cradle);
  if (!seat.has_value())
  {
    throw std::logic_error("Cradle cannot hold the seat");
  }
  week.seat = *seat;

  // D94's outpost, with D128's stores, at the run's start.
  const std::optional<StartingOutpost> start = AddStartingOutpost(universe, PLAYER_EMPIRE, week.cradle);
  if (!start.has_value())
  {
    throw std::logic_error("the starting outpost cannot be placed on Cradle");
  }
  week.start = *start;

  // Command's own sensor (3.1).
  const std::optional<CommonLogic::SensorId> sensor = universe.AddSensor(PLAYER_EMPIRE, week.cradle, week.start.region, PaleHarborReach());
  if (!sensor.has_value())
  {
    throw std::logic_error("Cradle cannot hold its sensor");
  }
  week.commandSensor = *sensor;

  // The raiders, with their base and D122's two raids.
  universe.SetHostile(PLAYER_EMPIRE, RAIDER_EMPIRE);
  universe.SetRaider(RAIDER_EMPIRE);
  week.raiders = ApplyFirstWeekRaids(universe, FirstWeekRaidPlan(valen, _seed));
  // A base that falls is followed by another.
  if (!universe.KeepRaiderBases(week.raiders.base, true, RaidsFrom()))
  {
    throw std::logic_error("the raiders' bases cannot be kept");
  }

  // The missing radio's sites: the dark wreck at Cradle, the service rack at Veil, and the pad at Marrow;
  // and the door at Tessaly Reach, where the raiders went; with them the records of the old war.
  if (!universe.KeepDiscoverySites(PLAYER_EMPIRE, week.cradle, week.veil) || !universe.KeepDiscoveryPad(week.marrow) ||
      !universe.KeepDiscoveryDoor(week.tessalyReach) || !universe.KeepDiscoveryOldWar(valen.FindBody("Splint")))
  {
    throw std::logic_error("the sites of the missing radio cannot be kept");
  }

  if (!universe.KeepChronicle(week.seat))
  {
    throw std::logic_error("the seat cannot keep its chronicle");
  }

  // D120's stream, from the end of the first session; what is found is found at Marrow.
  const SimTime firstSessionEnds = SimTime::Start() + SimDuration::Minutes(CommonLogic::OPPORTUNITY_FIRST_SESSION_MINUTES);
  if (!universe.StartOpportunities(week.seat, week.start.region, week.marrow, firstSessionEnds))
  {
    throw std::logic_error("the opportunity stream cannot start");
  }
  return week;
}

} // namespace GameLogic
