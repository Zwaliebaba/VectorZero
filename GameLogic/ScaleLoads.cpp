#include "pch.h"

#include "ScaleLoads.h"

#include "Flight.h"
#include "RaidPlan.h"
#include "Random.h"
#include "SimTime.h"
#include "Tuning.h"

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

constexpr int FORTNIGHT_DAYS = 14;
constexpr int COMPACT_SHUTTLES = 14;
constexpr int LANTERN_CALLS = 5;
constexpr std::int32_t COMPACT_THRUST_MILLI_G = 100;
constexpr std::int32_t LANTERN_THRUST_MILLI_G = 300;
constexpr std::uint32_t RAID_THRUST_STEPS_MILLI_G = 901; // 100 to 1000
constexpr std::uint32_t NEIGHBORHOOD_DEPARTURE_WINDOW_HOURS = 2 * FORTNIGHT_DAYS * 24;

[[nodiscard]] BodyId Body(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body");
  }
  return *body;
}

[[nodiscard]] SimTime AtHour(std::uint32_t _hours)
{
  return SimTime::Start() + SimDuration::Hours(static_cast<std::int64_t>(_hours));
}

void Fly(Universe& _universe, CommonLogic::EmpireId _empire, std::int32_t _points, BodyId _from, BodyId _to, SimTime _departure,
         const FlightProfile& _profile)
{
  if (!_universe.AddForceInFlight(_empire, _points, _from, _to, _departure, _profile).has_value())
  {
    throw std::logic_error("a stand-in flight cannot be flown");
  }
}

} // namespace

void AddFortnightOfTraffic(RulersDesk& _desk, std::uint64_t _seed, std::uint64_t _stream)
{
  Universe& universe = _desk.universe;
  const CommonLogic::StarSystem& arden = universe.System();
  NeuronCore::Random random(_seed, _stream);

  // The raiders: their base and a generated plan of raids (section 14, S4.9).
  static_cast<void>(ApplyRaidPlan(_desk, GenerateRaidPlan(_desk, _seed)));

  // The Compact between Brask and Tuve, a shuttle a day, at low burn.
  const BodyId moons[] = {Body(arden, "Brask"), Body(arden, "Tuve")};
  for (std::uint32_t day = 0; day < COMPACT_SHUTTLES; ++day)
  {
    Fly(universe, COMPACT_EMPIRE, 4 + static_cast<std::int32_t>(random.Below(3)), moons[day % 2], moons[(day + 1) % 2],
        AtHour(day * 24 + random.Below(24)), FlightProfile{COMPACT_THRUST_MILLI_G, std::nullopt});
  }

  // The Lantern Line: a freighter leaves every three days, Vesper Works to Halla and back in turn.
  const BodyId calls[] = {Body(arden, "Vesper Works"), Body(arden, "Halla")};
  for (std::uint32_t call = 0; call < LANTERN_CALLS; ++call)
  {
    Fly(universe, LANTERN_EMPIRE, 1, calls[call % 2], calls[(call + 1) % 2], AtHour(call * 72),
        FlightProfile{LANTERN_THRUST_MILLI_G, std::nullopt});
  }
}

Universe MakeNeighborhood(std::uint64_t _seed, std::uint64_t _stream)
{
  Universe universe(_seed, _stream);
  NeuronCore::Random random(_seed, _stream + 1);
  const auto bodies = static_cast<std::uint32_t>(universe.System().BodyCount());
  const auto anyBody = [&random, bodies] { return BodyId{static_cast<std::uint16_t>(random.Below(bodies))}; };

  for (std::uint8_t index = 0; index < NEIGHBORHOOD_EMPIRES; ++index)
  {
    const CommonLogic::EmpireId empire{index};
    const BodyId home = anyBody();
    const CommonLogic::PlaceId region = universe.AddRegion(empire, home);
    if (!universe.AddSeat(empire, home).has_value())
    {
      throw std::logic_error("a neighbor has no seat");
    }
    for (int sensor = 0; sensor < NEIGHBORHOOD_SENSORS_EACH; ++sensor)
    {
      if (!universe.AddSensor(empire, anyBody(), region, sensor == 0 ? HomeArrayReach() : PaleHarborReach()).has_value())
      {
        throw std::logic_error("a neighbor's sensor cannot be placed");
      }
    }
    for (int ship = 0; ship < NEIGHBORHOOD_SHIPS_EACH; ++ship)
    {
      const auto points = 1 + static_cast<std::int32_t>(random.Below(5));
      const BodyId from = anyBody();
      const BodyId to = anyBody();
      const bool docked = from == to || random.Below(3) == 0;
      const SimTime departure = AtHour(random.Below(NEIGHBORHOOD_DEPARTURE_WINDOW_HOURS)) - SimDuration::Days(FORTNIGHT_DAYS);
      const FlightProfile profile{static_cast<std::int32_t>(100 + random.Below(RAID_THRUST_STEPS_MILLI_G)), std::nullopt};
      if (docked || !universe.AddForceInFlight(empire, points, from, to, departure, profile).has_value())
      {
        static_cast<void>(universe.AddForce(empire, points, from));
      }
    }
  }
  return universe;
}

} // namespace GameLogic
