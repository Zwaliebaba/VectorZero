#include "pch.h"

#include "RaidPlan.h"

#include "Arden.h"
#include "Convoy.h"
#include "Random.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <functional>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace GameLogic
{

namespace
{

using CommonLogic::BodyId;
using CommonLogic::FlightProfile;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

/// The base is not named to the player until it has been found (section 14); this is the truth's
/// name for it, which the logs of the truth use.
constexpr std::string_view RAIDER_BASE_NAME = "Raiders' base";

/// A placement, a raid's target or its thrust is drawn again when it cannot be flown, up to this
/// many times. A coasting raid that cannot be placed in as many draws burns hard instead.
constexpr int DRAWS = 64;

/// A departure is found by the secant method, to the millisecond, in at most this many steps.
constexpr int DEPARTURE_STEPS = 64;
constexpr double DEPARTURE_TOLERANCE_SECONDS = 0.001;

constexpr double DEGREES_PER_TURN = 360.0;
constexpr std::int32_t MILLI_PER_UNIT = 1'000;
constexpr std::int64_t MINUTES_PER_HOUR = 60;
constexpr std::int64_t MINUTES_PER_DAY = 24 * MINUTES_PER_HOUR;

constexpr std::array<std::string_view, 4> BEHAVIOR_WORDS = {"burn", "low", "coast", "convoy"};
constexpr std::array<std::string_view, 4> ODDS_WORDS = {"evens", "3:2", "2:1", "any"};

[[nodiscard]] BodyId Body(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body");
  }
  return *body;
}

/// A whole number drawn evenly from _fewest to _most, both included.
[[nodiscard]] std::int64_t Draw(NeuronCore::Random& _random, std::int64_t _fewest, std::int64_t _most)
{
  return _fewest + static_cast<std::int64_t>(_random.Below(static_cast<std::uint32_t>(_most - _fewest + 1)));
}

/// The departure from _from at which a flight on _profile arrives at _to at _arrival, to the
/// millisecond. The orbits drift, so a long flight is planned from its own date, by the secant
/// method: a flight of weeks sees its ends move, and the arrival does not follow the departure one
/// for one. Nothing when the flight cannot be flown.
[[nodiscard]] std::optional<SimTime> DepartureFor(const CommonLogic::StarSystem& _system, BodyId _from, BodyId _to, SimTime _arrival,
                                                  const FlightProfile& _profile)
{
  const auto missFrom = [&](SimTime _departure) -> std::optional<double>
  {
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(_system, _from, _to, _departure, _profile);
    if (!flight.has_value())
    {
      return std::nullopt;
    }
    return (flight->arrival - _arrival).InSeconds();
  };

  const std::optional<double> missAtArrival = missFrom(_arrival);
  if (!missAtArrival.has_value())
  {
    return std::nullopt;
  }
  SimTime before = _arrival - SimDuration::SecondsRoundedUp(*missAtArrival);
  std::optional<double> missBefore = missFrom(before);
  SimTime after = before + SimDuration::Days(1);
  for (int step = 0; step < DEPARTURE_STEPS && missBefore.has_value(); ++step)
  {
    const std::optional<double> missAfter = missFrom(after);
    if (!missAfter.has_value())
    {
      return std::nullopt;
    }
    if (std::abs(*missAfter) <= DEPARTURE_TOLERANCE_SECONDS)
    {
      return after;
    }
    const double slope = (*missAfter - *missBefore) / (after - before).InSeconds();
    if (slope == 0.0)
    {
      return std::nullopt;
    }
    before = after;
    missBefore = missAfter;
    after = after - SimDuration::Milliseconds(static_cast<std::int64_t>(std::llround(*missAfter / slope * 1000.0)));
  }
  return std::nullopt;
}

/// The latest whole minute that is not before _time: a plan's start is written to the minute, and
/// a raid that leaves a little later arrives a little later, never before its slot.
[[nodiscard]] SimTime MinuteNotBefore(SimTime _time)
{
  const std::int64_t minutes = -CommonLogic::FloorDivide(-_time.InMilliseconds(), CommonLogic::MILLISECONDS_PER_MINUTE);
  return SimTime::Milliseconds(minutes * CommonLogic::MILLISECONDS_PER_MINUTE);
}

/// Whether a base on _orbit stays between CommonLogic::RAIDER_BASE_NEAREST_MILLI_AU and
/// CommonLogic::RAIDER_BASE_FARTHEST_MILLI_AU of Vesper Works, checked at each hour of the plan.
[[nodiscard]] bool StaysInRange(const CommonLogic::StarSystem& _system, BodyId _vesperWorks, const CommonLogic::Orbit& _orbit)
{
  constexpr double NEAREST = CommonLogic::RAIDER_BASE_NEAREST_MILLI_AU * CommonLogic::METERS_PER_AU / MILLI_PER_UNIT;
  constexpr double FARTHEST = CommonLogic::RAIDER_BASE_FARTHEST_MILLI_AU * CommonLogic::METERS_PER_AU / MILLI_PER_UNIT;
  for (std::int64_t hour = 0; hour <= CommonLogic::RAID_PLAN_DAYS * 24; ++hour)
  {
    const double seconds = SimDuration::Hours(hour).InSeconds();
    const double distance = CommonLogic::Distance(_orbit.PositionAt(seconds), _system.BodyPositionAt(_vesperWorks, seconds));
    if (distance < NEAREST || distance > FARTHEST)
    {
      return false;
    }
  }
  return true;
}

/// Where and when a convoy is met: at the body it leaves as it leaves, or at the body it reaches as
/// it arrives (the owner's answer of 5 December 2026).
struct ConvoyEnd
{
  BodyId body;
  SimTime time;
};

/// The ends of the convoys already sailed or scheduled in _universe, and of the sailings of its
/// routes, that fall late enough in the plan for a raid to be there first.
[[nodiscard]] std::vector<ConvoyEnd> ConvoyEnds(const Universe& _universe, const CommonLogic::StarSystem& _system)
{
  const SimTime earliest = SimTime::Start() + SimDuration::Hours(CommonLogic::CONVOY_RAID_LEAD_MOST_HOURS);
  const SimTime end = SimTime::Start() + SimDuration::Days(CommonLogic::RAID_PLAN_DAYS);
  std::vector<ConvoyEnd> ends;
  const auto add = [&](BodyId _body, SimTime _time)
  {
    if (_time >= earliest && _time < end)
    {
      ends.push_back({_body, _time});
    }
  };
  for (const Convoy& convoy : _universe.Convoys())
  {
    if (convoy.state == ConvoyState::Waiting)
    {
      add(convoy.from, convoy.departure);
    }
    if (convoy.state == ConvoyState::Waiting || convoy.state == ConvoyState::InFlight)
    {
      add(convoy.Destination(), convoy.arrival);
    }
  }
  for (const ConvoyRoute& route : _universe.Routes())
  {
    for (SimTime sailing = route.next; sailing < end; sailing += SimDuration::Days(route.intervalDays))
    {
      add(route.pattern.from, sailing);
      const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(_system, route.pattern.from, route.pattern.to, sailing,
                                                                                FlightProfile{route.pattern.thrustMilliG, std::nullopt});
      if (flight.has_value())
      {
        add(route.pattern.to, flight->arrival);
      }
    }
  }
  return ends;
}

/// A thrust for _behavior, drawn evenly from its band.
[[nodiscard]] std::int32_t DrawThrust(NeuronCore::Random& _random, RaidBehavior _behavior)
{
  constexpr std::int32_t HARD_FLOOR = CommonLogic::LOW_BURN_CEILING_MILLI_G + 1;
  switch (_behavior)
  {
  case RaidBehavior::Low:
    return static_cast<std::int32_t>(Draw(_random, CommonLogic::RAID_LOW_BURN_FLOOR_MILLI_G, CommonLogic::LOW_BURN_CEILING_MILLI_G));
  case RaidBehavior::Convoy:
    return static_cast<std::int32_t>(Draw(_random, CommonLogic::RAID_LOW_BURN_FLOOR_MILLI_G, CommonLogic::WARSHIP_THRUST_CEILING_MILLI_G));
  case RaidBehavior::Burn:
  case RaidBehavior::Coast:
    break;
  }
  return static_cast<std::int32_t>(Draw(_random, HARD_FLOOR, CommonLogic::WARSHIP_THRUST_CEILING_MILLI_G));
}

/// A plan's start for the file: "+3d 05:42" after the run began, "-17d 10:05" before it.
[[nodiscard]] std::string FormatStart(SimTime _start)
{
  const std::int64_t minutes = CommonLogic::FloorDivide(_start.InMilliseconds(), CommonLogic::MILLISECONDS_PER_MINUTE);
  const std::int64_t whole = minutes < 0 ? -minutes : minutes;
  return std::format("{}{}d {:02}:{:02}", minutes < 0 ? '-' : '+', whole / MINUTES_PER_DAY, whole % MINUTES_PER_DAY / MINUTES_PER_HOUR,
                     whole % MINUTES_PER_HOUR);
}

/// Thousandths as a decimal with three places: 620 is "0.620".
[[nodiscard]] std::string FormatThousandths(std::int32_t _thousandths)
{
  return std::format("{}.{:03}", _thousandths / MILLI_PER_UNIT, _thousandths % MILLI_PER_UNIT);
}

} // namespace

CommonLogic::FlightProfile ProfileOf(const Raid& _raid) noexcept
{
  if (_raid.behavior == RaidBehavior::Coast)
  {
    return {_raid.thrustMilliG, SimDuration::Minutes(CommonLogic::COAST_BURN_EACH_END_MINUTES)};
  }
  return {_raid.thrustMilliG, std::nullopt};
}

CommonLogic::Orbit BaseOrbit(const CommonLogic::StarSystem& _system, const RaiderBasePlacement& _placement)
{
  return BaseOrbit(_placement, _system.BodyPositionAt(Body(_system, "Vesper Works"), 0.0),
                   CommonLogic::ARDEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED);
}

CommonLogic::Orbit BaseOrbit(const RaiderBasePlacement& _placement, CommonLogic::Vec2 _anchorMeters,
                             double _gravitationalParameterCubicMetersPerSecondSquared)
{
  const double distance = _placement.distanceMilliAu * CommonLogic::METERS_PER_AU / MILLI_PER_UNIT;
  const double bearing = _placement.bearingDegrees * 2.0 * std::numbers::pi / DEGREES_PER_TURN;
  const CommonLogic::Vec2 position = _anchorMeters + CommonLogic::Vec2{distance * std::cos(bearing), distance * std::sin(bearing)};
  return CommonLogic::Orbit::Circular(position.Length(), _gravitationalParameterCubicMetersPerSecondSquared,
                                      std::atan2(position.y, position.x));
}

bool ConvoysDue(std::uint64_t _seed)
{
  NeuronCore::Random random(_seed, CONVOY_DRAW_STREAM);
  return Draw(random, 0, 99) >= CommonLogic::NO_CONVOY_FORTNIGHT_PERCENT;
}

RaidPlan GenerateRaidPlan(const RulersDesk& _desk, std::uint64_t _seed)
{
  NeuronCore::Random random(_seed, RAID_PLAN_STREAM);
  RaidPlan plan;
  plan.seed = _seed;

  // The flights are planned in a copy of the desk's system with the base added, as ApplyRaidPlan
  // will add it.
  CommonLogic::StarSystem system = _desk.universe.System();
  const BodyId vesperWorks = Body(system, "Vesper Works");
  bool placed = false;
  for (int draw = 0; draw < DRAWS && !placed; ++draw)
  {
    plan.base.distanceMilliAu =
      static_cast<std::int32_t>(Draw(random, CommonLogic::RAIDER_BASE_NEAREST_MILLI_AU, CommonLogic::RAIDER_BASE_FARTHEST_MILLI_AU));
    plan.base.bearingDegrees = static_cast<std::int32_t>(Draw(random, 0, static_cast<std::int64_t>(DEGREES_PER_TURN) - 1));
    placed = StaysInRange(system, vesperWorks, BaseOrbit(system, plan.base));
  }
  if (!placed)
  {
    throw std::logic_error("no base stays within its range of Vesper Works");
  }
  plan.base.guardPoints =
    static_cast<std::int32_t>(Draw(random, CommonLogic::RAIDER_BASE_GUARD_FEWEST_POINTS, CommonLogic::RAIDER_BASE_GUARD_MOST_POINTS));
  const BodyId base =
    system.AddBody(std::string(RAIDER_BASE_NAME), system.AddGroup(std::string(RAIDER_BASE_NAME), BaseOrbit(system, plan.base)), {});

  std::vector<BodyId> targets;
  for (const Settlement& settlement : _desk.universe.Truth().Settlements())
  {
    if (settlement.empire == PLAYER_EMPIRE)
    {
      targets.push_back(settlement.body);
    }
  }
  if (targets.empty())
  {
    throw std::logic_error("the desk has no settlement to raid");
  }
  const std::vector<ConvoyEnd> ends = ConvoyEnds(_desk.universe, system);

  constexpr std::int64_t SLOTS = CommonLogic::RAID_PLAN_DAYS / CommonLogic::RAID_SLOT_DAYS;
  constexpr std::int64_t SLOT_MINUTES = CommonLogic::RAID_SLOT_DAYS * MINUTES_PER_DAY;
  for (std::int64_t slot = 0; slot < SLOTS; ++slot)
  {
    Raid raid;
    raid.strengthPoints = static_cast<std::int32_t>(Draw(random, CommonLogic::RAID_FEWEST_POINTS, CommonLogic::RAID_MOST_POINTS));
    raid.odds = static_cast<CommonLogic::AcceptedOdds>(Draw(random, 0, static_cast<std::int64_t>(CommonLogic::AcceptedOdds::Any)));
    raid.behavior = static_cast<RaidBehavior>(Draw(random, 0, static_cast<std::int64_t>(RaidBehavior::Convoy)));
    if (raid.behavior == RaidBehavior::Convoy && ends.empty())
    {
      raid.behavior = static_cast<RaidBehavior>(Draw(random, 0, static_cast<std::int64_t>(RaidBehavior::Coast)));
    }
    const SimTime slotStart = SimTime::Start() + SimDuration::Days(slot * CommonLogic::RAID_SLOT_DAYS);

    std::optional<SimTime> departure;
    for (int draw = 0; !departure.has_value(); ++draw)
    {
      if (draw == DRAWS)
      {
        if (raid.behavior != RaidBehavior::Coast)
        {
          throw std::logic_error("a raid of the plan cannot be flown");
        }
        raid.behavior = RaidBehavior::Burn;
        draw = 0;
      }
      SimTime arrival;
      if (raid.behavior == RaidBehavior::Convoy)
      {
        const ConvoyEnd& end = ends[random.Below(static_cast<std::uint32_t>(ends.size()))];
        raid.target = end.body;
        arrival = end.time - SimDuration::Minutes(Draw(random, CommonLogic::CONVOY_RAID_LEAD_FEWEST_HOURS * MINUTES_PER_HOUR,
                                                       CommonLogic::CONVOY_RAID_LEAD_MOST_HOURS * MINUTES_PER_HOUR));
      }
      else
      {
        raid.target = targets[random.Below(static_cast<std::uint32_t>(targets.size()))];
        arrival = slotStart + SimDuration::Minutes(Draw(random, 0, SLOT_MINUTES - 1));
      }
      raid.thrustMilliG = DrawThrust(random, raid.behavior);
      departure = DepartureFor(system, base, raid.target, arrival, ProfileOf(raid));
      if (departure.has_value() && raid.behavior == RaidBehavior::Coast &&
          arrival - *departure > SimDuration::Days(CommonLogic::COAST_LONGEST_FLIGHT_DAYS))
      {
        departure.reset();
      }
    }
    raid.start = MinuteNotBefore(*departure);
    plan.raids.push_back(raid);
  }
  std::ranges::stable_sort(plan.raids, {}, &Raid::start);
  return plan;
}

RaiderForces ApplyRaidPlan(RulersDesk& _desk, const RaidPlan& _plan)
{
  return ApplyRaidPlan(_desk.universe, _plan, BaseOrbit(_desk.universe.System(), _plan.base));
}

RaiderForces ApplyRaidPlan(Universe& _universe, const RaidPlan& _plan, const CommonLogic::Orbit& _baseOrbit,
                           std::optional<CommonLogic::GroupId> _baseParent)
{
  Universe& universe = _universe;
  RaiderForces forces;
  forces.base = universe.AddLoneBody(std::string(RAIDER_BASE_NAME), _baseOrbit, _baseParent);
  forces.region = universe.AddRegion(RAIDER_EMPIRE, forces.base);
  const std::optional<CommonLogic::SensorId> sensor = universe.AddSensor(RAIDER_EMPIRE, forces.base, forces.region, PaleHarborReach());
  if (!sensor.has_value())
  {
    throw std::logic_error("the raiders' base has no sensor");
  }
  forces.sensor = *sensor;
  forces.guard = universe.AddForce(RAIDER_EMPIRE, _plan.base.guardPoints, forces.base);

  for (const Raid& raid : _plan.raids)
  {
    const std::optional<CommonLogic::ForceId> force = FlyRaid(universe, forces.base, raid);
    if (!force.has_value())
    {
      throw std::logic_error("a raid of the plan cannot be flown");
    }
    forces.raids.push_back(*force);
  }
  return forces;
}

std::optional<CommonLogic::ForceId> FlyRaid(Universe& _universe, CommonLogic::BodyId _base, const Raid& _raid)
{
  const std::optional<CommonLogic::ForceId> force =
    _universe.AddForceInFlight(RAIDER_EMPIRE, _raid.strengthPoints, _base, _raid.target, _raid.start, ProfileOf(_raid));
  if (!force.has_value() || !_universe.SetHome(*force, _base) || !_universe.SetAcceptedOdds(*force, _raid.odds))
  {
    return std::nullopt;
  }
  return force;
}

std::string FormatRaidPlan(const RaidPlan& _plan, const CommonLogic::StarSystem& _system)
{
  std::string text = std::format("seed {}\n", _plan.seed);
  text += std::format("base {} AU, {} deg, guard {}\n", FormatThousandths(_plan.base.distanceMilliAu), _plan.base.bearingDegrees,
                      _plan.base.guardPoints);
  for (const Raid& raid : _plan.raids)
  {
    text += std::format("raid {}, {}, {}, {}, {} g, {}\n", FormatStart(raid.start), raid.strengthPoints, _system.BodyAt(raid.target).name,
                        BEHAVIOR_WORDS.at(static_cast<std::size_t>(raid.behavior)), FormatThousandths(raid.thrustMilliG),
                        ODDS_WORDS.at(static_cast<std::size_t>(raid.odds)));
  }
  return text;
}

} // namespace GameLogic
