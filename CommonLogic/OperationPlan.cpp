#include "pch.h"

#include "OperationPlan.h"

#include "SaveArchive.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

namespace
{

// An identification takes a contact, an empire, a strength and a time.
constexpr std::size_t IDENTIFICATION_BYTES = 2 + 1 + 4 + 8;

// A departure is moved by however far the arrival misses; inside a group the flight takes the same
// time on every date and one step settles it, and between groups a few do.
constexpr int RETURN_ITERATIONS = 16;

// A scout's pass is found by doubling a bound until it holds, then halving to the millisecond.
constexpr int PASS_DOUBLINGS = 40;

// The byte that says a moment failed, 0 or 1, has these added.
constexpr std::uint8_t FAILED_FLAG = 0x01;
constexpr std::uint8_t LOST_FLAG = 0x02;
constexpr std::uint8_t BATTLE_FLAG = 0x04;
constexpr std::uint8_t LOOT_FLAG = 0x08; // with BATTLE_FLAG: what it took back follows the battle

/// The byte of a moment that failed, was lost, or met an enemy, and the battle after it when it did.
void SerializeMomentFlags(NeuronCore::SaveArchive& _archive, bool& _failed, bool& _lost, std::optional<BattleReport>& _battle)
{
  auto flags = static_cast<std::uint8_t>((_failed ? FAILED_FLAG : 0) | (_lost ? LOST_FLAG : 0) | (_battle.has_value() ? BATTLE_FLAG : 0) |
                                         (_battle.has_value() && _battle->HasLoot() ? LOOT_FLAG : 0));
  _archive.Value(flags);
  if (_archive.IsReading())
  {
    _failed = (flags & FAILED_FLAG) != 0;
    _lost = (flags & LOST_FLAG) != 0;
    _battle.reset();
    if ((flags & BATTLE_FLAG) != 0)
    {
      _battle.emplace();
    }
  }
  const bool hasLoot = (flags & LOOT_FLAG) != 0;
  if (flags > (FAILED_FLAG | LOST_FLAG | BATTLE_FLAG | LOOT_FLAG) || (_lost && !_failed) || (hasLoot && !_battle.has_value()))
  {
    _archive.Fail();
  }
  if (_battle.has_value())
  {
    _battle->Serialize(_archive);
    if (hasLoot)
    {
      _archive.Value(_battle->materialsTenths);
      _archive.Value(_battle->propellantTenths);
      if (_battle->materialsTenths < 0 || _battle->propellantTenths < 0 || !_battle->HasLoot())
      {
        _archive.Fail();
      }
    }
  }
}

template <typename T> void SerializeOptional(NeuronCore::SaveArchive& _archive, std::optional<T>& _value, auto&& _serializeValue)
{
  bool present = _value.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _value.reset();
    if (present && _archive.IsGood())
    {
      _value.emplace();
    }
  }
  if (_value.has_value())
  {
    _serializeValue(*_value);
  }
}

} // namespace

void OperationPlan::Serialize(NeuronCore::SaveArchive& _archive)
{
  // Ships that fly together are marked in the aim's top bit and follow the convoy, so a plan without
  // them keeps its bytes. That they run dark is the bit below it.
  auto aimOnDisk =
    static_cast<std::uint8_t>(static_cast<std::uint8_t>(aim) | (ships.empty() ? 0 : PLAN_SHIPS_FLAG) | (runsDark ? PLAN_DARK_FLAG : 0));
  _archive.Value(aimOnDisk);
  const bool hasShips = (aimOnDisk & PLAN_SHIPS_FLAG) != 0;
  aim = static_cast<Aim>(aimOnDisk & static_cast<std::uint8_t>(~(PLAN_SHIPS_FLAG | PLAN_DARK_FLAG)));
  runsDark = (aimOnDisk & PLAN_DARK_FLAG) != 0;
  _archive.Value(target.index);
  _archive.Value(thrustMilliG);
  _archive.Value(end);
  returnBy.Serialize(_archive);
  SerializeOptional(_archive, odds, [&](AcceptedOdds& _odds) { _archive.Value(_odds); });
  _archive.Value(convoy);
  auto shipCount = static_cast<std::uint8_t>(std::min(ships.size(), STRIKE_MOST_SHIPS + 1));
  if (hasShips)
  {
    _archive.Value(shipCount);
  }
  if (_archive.IsReading())
  {
    ships.assign(hasShips && _archive.IsGood() && shipCount <= STRIKE_MOST_SHIPS ? std::size_t{shipCount} : std::size_t{0},
                 std::uint32_t{0});
  }
  if (hasShips && shipCount == ships.size())
  {
    for (std::uint32_t& ship : ships)
    {
      _archive.Value(ship);
    }
  }
  if (hasShips && (shipCount != ships.size() || !HasValidShips()))
  {
    _archive.Fail();
  }
  if (static_cast<std::uint8_t>(aim) >= AIM_COUNT || !HasValidProfile() || static_cast<std::uint8_t>(end) >= END_CONDITION_COUNT ||
      (odds.has_value() && *odds > AcceptedOdds::Any))
  {
    _archive.Fail();
  }
}

void BattleReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(ownPoints);
  _archive.Value(ownLeft);
  _archive.Value(enemyPoints);
  _archive.Value(enemyLeft);
  _archive.Value(fought);
  _archive.Value(held);
  if (ownLeft < 0 || ownLeft > ownPoints || enemyLeft < 0 || enemyLeft > enemyPoints)
  {
    _archive.Fail();
  }
}

void Expectation::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(moment);
  at.Serialize(_archive);
  due.Serialize(_archive);
  SerializeOptional(_archive, heard, [&](SimTime& _time) { _time.Serialize(_archive); });
  SerializeMomentFlags(_archive, failed, lost, battle);
  if (static_cast<std::uint8_t>(moment) >= OPERATION_MOMENT_COUNT)
  {
    _archive.Fail();
  }
}

void OperationReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(order);
  _archive.Value(moment);
  at.Serialize(_archive);
  _archive.Value(body.index);
  SerializeOptional(_archive, force, [&](ForceReport& _force) { _force.Serialize(_archive); });
  _archive.Value(fought);
  SerializeMomentFlags(_archive, failed, lost, battle);
  std::uint64_t count = seen.size();
  _archive.Count(count, IDENTIFICATION_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    seen.assign(static_cast<std::size_t>(count), Identification{});
  }
  for (Identification& identification : seen)
  {
    identification.Serialize(_archive);
  }
  if (static_cast<std::uint8_t>(moment) >= OPERATION_MOMENT_COUNT)
  {
    _archive.Fail();
  }
}

SimTime TurnsRoundAt(const Flight& _flight) noexcept
{
  return _flight.departure + SimDuration::SecondsRoundedUp(_flight.burnSeconds);
}

std::optional<SimTime> ScoutPassesAt(const StarSystem& _system, BodyId _from, BodyId _target, SimTime _departure,
                                     std::int32_t _thrustMilliG)
{
  if (_from == _target || _thrustMilliG <= 0)
  {
    return std::nullopt;
  }
  const double acceleration = AccelerationMetersPerSecondSquared(_thrustMilliG);
  const auto passed = [&](std::int64_t _flownMilliseconds)
  {
    const SimTime at = _departure + SimDuration::Milliseconds(_flownMilliseconds);
    const double flown = SimDuration::Milliseconds(_flownMilliseconds).InSeconds();
    const double gap = Distance(_system.BodyPositionAt(_target, at.InSeconds()), _system.BodyPositionAt(_from, at.InSeconds()));
    return 0.5 * acceleration * flown * flown >= gap;
  };

  // The first millisecond it has passed: a bound that holds, then halves of the gap to it.
  std::int64_t before = 0;
  std::int64_t after = 1'000;
  int doublings = 0;
  while (!passed(after))
  {
    if (++doublings > PASS_DOUBLINGS)
    {
      return std::nullopt;
    }
    before = after;
    after *= 2;
  }
  while (after - before > 1)
  {
    const std::int64_t middle = before + (after - before) / 2;
    (passed(middle) ? after : before) = middle;
  }
  return _departure + SimDuration::Milliseconds(after);
}

std::optional<Flight> PlanReturn(const StarSystem& _system, BodyId _from, BodyId _to, SimTime _earliest, SimTime _returnBy,
                                 const FlightProfile& _profile)
{
  // The latest departure tried that is home in time; a miss late is moved a millisecond further.
  SimTime departure = _returnBy;
  std::optional<Flight> best;
  for (int step = 0; step < RETURN_ITERATIONS; ++step)
  {
    const std::optional<Flight> flight = PlanFlight(_system, _from, _to, departure, _profile);
    if (!flight.has_value())
    {
      return std::nullopt;
    }
    const SimDuration miss = flight->arrival - _returnBy;
    if (miss <= SimDuration::Milliseconds(0) && (!best.has_value() || flight->departure > best->departure))
    {
      best = flight;
    }
    if (miss <= SimDuration::Milliseconds(0) && miss > SimDuration::Milliseconds(-2))
    {
      break;
    }
    departure = departure - miss - (miss > SimDuration::Milliseconds(0) ? SimDuration::Milliseconds(1) : SimDuration::Milliseconds(0));
  }
  if (best.has_value() && best->departure >= _earliest)
  {
    return best;
  }
  return PlanFlight(_system, _from, _to, _earliest, _profile);
}

std::int64_t OperationChargeTenths(const Flight& _outbound, std::int32_t _strengthPoints, bool _returns) noexcept
{
  const std::int64_t leg = PropellantChargeTenths(_outbound, _strengthPoints);
  return _returns ? 2 * leg : leg;
}

} // namespace CommonLogic
