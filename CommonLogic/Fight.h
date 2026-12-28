#pragma once

#include "Tuning.h"

#include <cstddef>
#include <cstdint>

namespace NeuronCore
{
class Random;
}

namespace CommonLogic
{

/// The most by which an enemy may outnumber a force and still be fought (section 13). Each region
/// carries one; a force on an operation may carry its own. The values are saved.
enum class AcceptedOdds : std::uint8_t
{
  Evens = 0,      // no more than its own strength
  ThreeToTwo = 1, // one and a half to one: the governor's default
  TwoToOne = 2,
  Any = 3
};

inline constexpr AcceptedOdds DEFAULT_ACCEPTED_ODDS = AcceptedOdds::ThreeToTwo;

/// Whether a force that counts _ownPoints fights an enemy it counts at _enemyPoints. Both counts
/// include any dug-in point.
[[nodiscard]] constexpr bool Accepts(AcceptedOdds _odds, std::int32_t _ownPoints, std::int32_t _enemyPoints) noexcept
{
  switch (_odds)
  {
  case AcceptedOdds::Evens:
    return _enemyPoints <= _ownPoints;
  case AcceptedOdds::ThreeToTwo:
    return 2 * _enemyPoints <= 3 * _ownPoints;
  case AcceptedOdds::TwoToOne:
    return _enemyPoints <= 2 * _ownPoints;
  case AcceptedOdds::Any:
    return true;
  }
  return false;
}

/// Everything one side has at a place, fighting as one force (section 13).
struct FightSide
{
  std::int32_t points = 0;
  bool dugIn = false;      // a guard at its own settlement
  bool thereFirst = false; // takes the field on a tie

  /// What being dug in adds: section 13's one point, or at a base what its Defences give (D97).
  std::int32_t dugInPoints = DUG_IN_POINTS;

  /// What catching the other side cold adds while it has any strength (D434): counted as dug-in points
  /// are, in every comparison and in none of the losses it deals.
  std::int32_t surprisePoints = 0;

  /// Whether its dug-in points are a base's walls: they fight beside its ships as they do alone, dealing
  /// losses with them, taking what the ships cannot, and standing on when the last ship is gone (D135,
  /// D136, D443). A dug-in point that is no wall goes with the ships and deals nothing.
  bool walled = false;
};

/// What a side counts in a comparison: its strength, and its dug-in points while it has any.
[[nodiscard]] constexpr std::int32_t EffectivePoints(std::int32_t _points, bool _dugIn, std::int32_t _dugInPoints = DUG_IN_POINTS) noexcept
{
  return _points > 0 && _dugIn ? _points + _dugInPoints : _points;
}

/// The dug-in points a base's Defences at _level give its guard (D97; SA.3, ADR-032): none at level
/// 0, and DEFENSES_DUG_IN_POINTS from level 1, whose one point is section 13's.
[[nodiscard]] constexpr std::int32_t DefensesDugInPoints(std::int32_t _level) noexcept
{
  return _level >= 1 && static_cast<std::size_t>(_level) <= DEFENSES_DUG_IN_POINTS.size()
           ? DEFENSES_DUG_IN_POINTS[static_cast<std::size_t>(_level - 1)]
           : 0;
}

struct FightResult
{
  std::int32_t firstLeft = 0;
  std::int32_t secondLeft = 0;
  bool firstHolds = false; // the side holding the field; the other falls back, or is destroyed
  bool decisive = false;   // one side had at least double the other's strength

  /// What each side was dealt, before its strength ran out: half the other's strength, at least a
  /// point, and the die's; in a decisive fight half the loser's strength to the winner, and to the
  /// loser all it counted, dug-in points included. A side whose losses fall on more than its ships,
  /// as a guard's do on its walls (D136), reads its whole loss here.
  std::int32_t firstLoss = 0;
  std::int32_t secondLoss = 0;
};

/// The fight of section 13 between _first and _second, with _die the throw of one die, 1 to 6. A
/// decisive fight throws no die, and _die is not read.
[[nodiscard]] FightResult Fight(const FightSide& _first, const FightSide& _second, std::int32_t _die) noexcept;

/// One throw of a die, 1 to 6.
[[nodiscard]] std::int32_t ThrowDie(NeuronCore::Random& _random) noexcept;

} // namespace CommonLogic
