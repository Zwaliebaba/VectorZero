#include "pch.h"

#include "RulersDesk.h"

#include "Arden.h"
#include "Units.h"

#include <cstdlib>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace GameLogic
{

using CommonLogic::BodyId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace
{

// Section 12's pools: what each holds at the start and the part of it that cannot be plundered,
// in tenths of a unit. Each pool's rate is its settlements' shares, below.
struct PoolStart
{
  std::int64_t amountTenths;
  std::int64_t reserveTenths;
};

constexpr PoolStart HOME_MATERIALS = {1'200, 700};
constexpr PoolStart HOME_PROPELLANT = {500, 280};
constexpr PoolStart VESPER_MATERIALS = {400, 200};
constexpr PoolStart VESPER_PROPELLANT = {900, 420};
constexpr PoolStart PALE_MATERIALS = {300, 150};
constexpr PoolStart PALE_PROPELLANT = {800, 560};

// Section 12's shares, in tenths a day: what each settlement makes, or uses if negative.
constexpr std::int64_t BRASK_MATERIALS_PER_DAY_TENTHS = 100;
constexpr std::int64_t HALLA_PROPELLANT_PER_DAY_TENTHS = -30;
constexpr std::int64_t TUVE_PROPELLANT_PER_DAY_TENTHS = -10;
constexpr std::int64_t VESPER_WORKS_PROPELLANT_PER_DAY_TENTHS = 40;
constexpr std::int64_t VESPER_CUT_PROPELLANT_PER_DAY_TENTHS = 20;
constexpr std::int64_t PALE_HARBOR_PROPELLANT_PER_DAY_TENTHS = 30;
constexpr std::int64_t FARPOINT_PROPELLANT_PER_DAY_TENTHS = 50;

// Section 12's forces, by strength.
constexpr std::int32_t HOME_SQUADRON_POINTS = 6;
constexpr std::int32_t ESCORT_POINTS = 2;
constexpr std::int32_t COURT_SHIP_POINTS = 1;
constexpr std::int32_t VESPER_GUARD_POINTS = 3;
constexpr std::int32_t PALE_GUARD_POINTS = 2;
constexpr std::int32_t RELIEF_POINTS = 2;

// When the two forces already in flight arrive: the court ship on Tuesday at 07:00, R-1 on
// Thursday. Section 12 gives R-1 a day and no hour; 07:00 is this setup's choice.
constexpr std::int64_t COURT_SHIP_ARRIVAL_HOURS = 24;
constexpr std::int64_t RELIEF_ARRIVAL_HOURS = 72;

// Section 12's convoys: when the two in flight arrive, what they carry, in tenths, and when Vesper's
// weekly convoy first leaves. Its load is a convoy load.
constexpr std::int64_t V7_ARRIVAL_HOURS = 53;  // Wednesday 12:00
constexpr std::int64_t P2_ARRIVAL_HOURS = 131; // Saturday 18:00
constexpr std::int64_t V7_CARGO_TENTHS = 300;
constexpr std::int64_t P2_CARGO_TENTHS = 200;
constexpr std::int64_t VESPER_ROUTE_FIRST_HOURS = 24; // Tuesday 07:00
constexpr std::int64_t TENTHS = 10;

// A departure is found by moving it by however far the arrival misses; the flight time changes
// slowly with the date, so a few steps settle it to the millisecond.
constexpr int DEPARTURE_ITERATIONS = 16;

[[nodiscard]] BodyId Body(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body");
  }
  return *body;
}

/// The departure from _from at which a flight on _profile arrives at _to at _arrival, to the
/// millisecond or as near as rounding the arrival up allows.
[[nodiscard]] SimTime DepartureFor(const CommonLogic::StarSystem& _system, BodyId _from, BodyId _to, SimTime _arrival,
                                   const CommonLogic::FlightProfile& _profile)
{
  SimTime departure = _arrival;
  for (int step = 0; step < DEPARTURE_ITERATIONS; ++step)
  {
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(_system, _from, _to, departure, _profile);
    if (!flight.has_value())
    {
      throw std::logic_error("section 12 names a flight that cannot be flown");
    }
    const SimDuration miss = _arrival - flight->arrival;
    if (std::llabs(miss.InMilliseconds()) <= 1)
    {
      break;
    }
    departure = departure + miss;
  }
  return departure;
}

[[nodiscard]] CommonLogic::SensorReach Reach(double _hardBurnAu, double _lowBurnAu, double _coastingKilometers) noexcept
{
  return {_hardBurnAu * CommonLogic::METERS_PER_AU, _lowBurnAu * CommonLogic::METERS_PER_AU,
          _coastingKilometers * CommonLogic::METERS_PER_KILOMETER};
}

} // namespace

CommonLogic::SensorReach HomeArrayReach() noexcept
{
  return Reach(CommonLogic::HOME_ARRAY_HARD_BURN_REACH_AU, CommonLogic::HOME_ARRAY_LOW_BURN_REACH_AU,
               CommonLogic::HOME_ARRAY_COASTING_REACH_KILOMETERS);
}

CommonLogic::SensorReach VesperWorksReach() noexcept
{
  return Reach(CommonLogic::VESPER_WORKS_HARD_BURN_REACH_AU, CommonLogic::VESPER_WORKS_LOW_BURN_REACH_AU,
               CommonLogic::VESPER_WORKS_COASTING_REACH_KILOMETERS);
}

CommonLogic::SensorReach PaleHarborReach() noexcept
{
  return Reach(CommonLogic::PALE_HARBOR_HARD_BURN_REACH_AU, CommonLogic::PALE_HARBOR_LOW_BURN_REACH_AU,
               CommonLogic::PALE_HARBOR_COASTING_REACH_KILOMETERS);
}

CommonLogic::SensorReach FarpointReach() noexcept
{
  return Reach(CommonLogic::FARPOINT_HARD_BURN_REACH_AU, CommonLogic::FARPOINT_LOW_BURN_REACH_AU,
               CommonLogic::FARPOINT_COASTING_REACH_KILOMETERS);
}

RulersDesk MakeRulersDesk(std::uint64_t _seed, std::uint64_t _stream, std::int32_t _delayScaleHundredths)
{
  RulersDesk desk{Universe(_seed, _stream, _delayScaleHundredths)};
  Universe& universe = desk.universe;
  const CommonLogic::StarSystem& arden = universe.System();

  const auto pool = [&](const PoolStart& _start, CommonLogic::Resource _resource)
  { return universe.AddPool(_start.amountTenths, 0, _resource, _start.reserveTenths); };
  desk.homeMaterials = pool(HOME_MATERIALS, CommonLogic::Resource::Materials);
  desk.homePropellant = pool(HOME_PROPELLANT, CommonLogic::Resource::Propellant);
  desk.vesperMaterials = pool(VESPER_MATERIALS, CommonLogic::Resource::Materials);
  desk.vesperPropellant = pool(VESPER_PROPELLANT, CommonLogic::Resource::Propellant);
  desk.paleMaterials = pool(PALE_MATERIALS, CommonLogic::Resource::Materials);
  desk.palePropellant = pool(PALE_PROPELLANT, CommonLogic::Resource::Propellant);

  const BodyId halla = Body(arden, "Halla");
  const BodyId brask = Body(arden, "Brask");
  const BodyId tuve = Body(arden, "Tuve");
  const BodyId vesperWorks = Body(arden, "Vesper Works");
  const BodyId vesperCut = Body(arden, "Vesper Cut");
  const BodyId paleHarbor = Body(arden, "Pale Harbor");
  const BodyId farpoint = Body(arden, "Farpoint");

  const CommonLogic::FlightProfile warship{CommonLogic::MILLI_G_PER_G, std::nullopt};
  const auto inFlight = [&](std::int32_t _points, BodyId _from, BodyId _to, std::int64_t _arrivalHours)
  {
    const SimTime arrival = SimTime::Start() + SimDuration::Hours(_arrivalHours);
    const std::optional<CommonLogic::ForceId> force =
      universe.AddForceInFlight(PLAYER_EMPIRE, _points, _from, _to, DepartureFor(arden, _from, _to, arrival, warship), warship);
    if (!force.has_value())
    {
      throw std::logic_error("section 12 names a flight that cannot be flown");
    }
    return *force;
  };
  desk.homeSquadron = universe.AddForce(PLAYER_EMPIRE, HOME_SQUADRON_POINTS, halla);
  desk.escort = universe.AddForce(PLAYER_EMPIRE, ESCORT_POINTS, halla);
  desk.courtShip = inFlight(COURT_SHIP_POINTS, halla, vesperWorks, COURT_SHIP_ARRIVAL_HOURS);
  desk.vesperGuard = universe.AddForce(PLAYER_EMPIRE, VESPER_GUARD_POINTS, vesperWorks);
  desk.paleGuard = universe.AddForce(PLAYER_EMPIRE, PALE_GUARD_POINTS, paleHarbor);
  desk.relief = inFlight(RELIEF_POINTS, vesperWorks, paleHarbor, RELIEF_ARRIVAL_HOURS);

  desk.home = universe.AddRegion(PLAYER_EMPIRE, halla);
  desk.vesper = universe.AddRegion(PLAYER_EMPIRE, vesperWorks);
  desk.pale = universe.AddRegion(PLAYER_EMPIRE, paleHarbor);
  const bool assigned = universe.AssignPool(desk.home, desk.homeMaterials) && universe.AssignPool(desk.home, desk.homePropellant) &&
                        universe.AssignPool(desk.vesper, desk.vesperMaterials) && universe.AssignPool(desk.vesper, desk.vesperPropellant) &&
                        universe.AssignPool(desk.pale, desk.paleMaterials) && universe.AssignPool(desk.pale, desk.palePropellant);
  if (!assigned)
  {
    throw std::logic_error("a pool of section 12 has no region");
  }

  using CommonLogic::SettlementKind;
  const auto settlement = [&](BodyId _body, CommonLogic::PlaceId _region, SettlementKind _kind, std::vector<Share> _shares)
  {
    const std::optional<SettlementId> added = universe.AddSettlement(PLAYER_EMPIRE, _body, _region, _kind, std::move(_shares));
    if (!added.has_value())
    {
      throw std::logic_error("a settlement of section 12 cannot be placed");
    }
    return *added;
  };
  desk.halla = settlement(halla, desk.home, SettlementKind::Home, {{desk.homePropellant, HALLA_PROPELLANT_PER_DAY_TENTHS}});
  desk.brask = settlement(brask, desk.home, SettlementKind::Outpost, {{desk.homeMaterials, BRASK_MATERIALS_PER_DAY_TENTHS}});
  desk.tuve = settlement(tuve, desk.home, SettlementKind::Developed, {{desk.homePropellant, TUVE_PROPELLANT_PER_DAY_TENTHS}});
  desk.vesperWorks =
    settlement(vesperWorks, desk.vesper, SettlementKind::Developed, {{desk.vesperPropellant, VESPER_WORKS_PROPELLANT_PER_DAY_TENTHS}});
  desk.vesperCut =
    settlement(vesperCut, desk.vesper, SettlementKind::Outpost, {{desk.vesperPropellant, VESPER_CUT_PROPELLANT_PER_DAY_TENTHS}});
  desk.paleHarbor =
    settlement(paleHarbor, desk.pale, SettlementKind::Developed, {{desk.palePropellant, PALE_HARBOR_PROPELLANT_PER_DAY_TENTHS}});
  desk.farpoint = settlement(farpoint, desk.pale, SettlementKind::Outpost, {{desk.palePropellant, FARPOINT_PROPELLANT_PER_DAY_TENTHS}});
  universe.SetYard(desk.tuve, true);
  universe.SetYard(desk.vesperWorks, true);
  universe.SetHostile(PLAYER_EMPIRE, RAIDER_EMPIRE);

  const auto command = [&](CommonLogic::ForceId _force)
  {
    const std::optional<CommonLogic::PlaceId> added = universe.AddCommand(_force);
    if (!added.has_value())
    {
      throw std::logic_error("a force of section 12 is missing");
    }
    return *added;
  };
  desk.homeSquadronCommand = command(desk.homeSquadron);
  desk.escortCommand = command(desk.escort);
  desk.courtShipCommand = command(desk.courtShip);
  desk.vesperGuardCommand = command(desk.vesperGuard);
  desk.paleGuardCommand = command(desk.paleGuard);
  desk.reliefCommand = command(desk.relief);

  const auto sensor = [&](BodyId _body, CommonLogic::PlaceId _region, const CommonLogic::SensorReach& _reach)
  {
    const std::optional<CommonLogic::SensorId> added = universe.AddSensor(PLAYER_EMPIRE, _body, _region, _reach);
    if (!added.has_value())
    {
      throw std::logic_error("a sensor of section 12 has no region");
    }
    return *added;
  };
  desk.homeArray = sensor(halla, desk.home, HomeArrayReach());
  desk.vesperWorksSensor = sensor(vesperWorks, desk.vesper, VesperWorksReach());
  desk.paleHarborSensor = sensor(paleHarbor, desk.pale, PaleHarborReach());
  desk.farpointSensor = sensor(farpoint, desk.pale, FarpointReach());

  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(PLAYER_EMPIRE, vesperWorks, desk.courtShip);
  if (!seat.has_value())
  {
    throw std::logic_error("the court ship is missing");
  }
  desk.seat = *seat;

  universe.SetRaider(RAIDER_EMPIRE);
  universe.AddTraderPort(halla);
  universe.AddTraderPort(vesperWorks);
  return desk;
}

void AddConvoys(RulersDesk& _desk)
{
  Universe& universe = _desk.universe;
  const CommonLogic::StarSystem& arden = universe.System();
  const BodyId halla = Body(arden, "Halla");
  const BodyId vesperWorks = Body(arden, "Vesper Works");
  const BodyId paleHarbor = Body(arden, "Pale Harbor");
  const CommonLogic::FlightProfile freighter{CommonLogic::FREIGHTER_THRUST_MILLI_G, std::nullopt};

  const auto convoy = [&](BodyId _from, std::uint32_t _fromPool, std::int64_t _cargoTenths)
  {
    Convoy made;
    made.empire = PLAYER_EMPIRE;
    made.from = _from;
    made.to = halla;
    made.fromPool = _fromPool;
    made.toPool = _desk.homePropellant;
    made.loadedTenths = _cargoTenths;
    made.cargoTenths = _cargoTenths;
    return made;
  };
  const auto inFlight = [&](Convoy _convoy, std::int64_t _arrivalHours)
  {
    const SimTime arrival = SimTime::Start() + SimDuration::Hours(_arrivalHours);
    _convoy.departure = DepartureFor(arden, _convoy.from, _convoy.to, arrival, freighter);
    const std::optional<std::uint32_t> added = universe.AddConvoy(_convoy);
    if (!added.has_value())
    {
      throw std::logic_error("a convoy of section 12 cannot sail");
    }
    return *added;
  };
  _desk.v7 = inFlight(convoy(vesperWorks, _desk.vesperPropellant, V7_CARGO_TENTHS), V7_ARRIVAL_HOURS);
  Convoy consignment = convoy(paleHarbor, _desk.palePropellant, P2_CARGO_TENTHS);
  consignment.consignment = true;
  _desk.p2 = inFlight(consignment, P2_ARRIVAL_HOURS);

  ConvoyRoute weekly;
  weekly.pattern = convoy(vesperWorks, _desk.vesperPropellant, CommonLogic::CONVOY_LOAD_UNITS * TENTHS);
  weekly.next = SimTime::Start() + SimDuration::Hours(VESPER_ROUTE_FIRST_HOURS);
  if (!universe.AddRoute(weekly))
  {
    throw std::logic_error("Vesper's convoy cannot be scheduled");
  }
}

} // namespace GameLogic
