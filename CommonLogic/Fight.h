#pragma once

#include "Tuning.h"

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
};

/// What a side counts in a comparison: its strength, and the dug-in point while it has any.
[[nodiscard]] constexpr std::int32_t EffectivePoints(std::int32_t _points, bool _dugIn) noexcept
{
  return _points > 0 && _dugIn ? _points + DUG_IN_POINTS : _points;
}

struct FightResult
{
  std::int32_t firstLeft = 0;
  std::int32_t secondLeft = 0;
  bool firstHolds = false; // the side holding the field; the other falls back, or is destroyed
  bool decisive = false;   // one side had at least double the other's strength
};

/// The fight of section 13 between _first and _second, with _die the throw of one die, 1 to 6. A
/// decisive fight throws no die, and _die is not read.
[[nodiscard]] FightResult Fight(const FightSide& _first, const FightSide& _second, std::int32_t _die) noexcept;

/// One throw of a die, 1 to 6.
[[nodiscard]] std::int32_t ThrowDie(NeuronCore::Random& _random) noexcept;

} // namespace CommonLogic
