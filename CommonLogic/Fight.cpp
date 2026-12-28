#include "pch.h"

#include "Fight.h"

#include "Random.h"

#include <algorithm>

namespace CommonLogic
{

namespace
{

constexpr std::int32_t DIE_FACES = 6;
constexpr std::int32_t STRONGER_UNLUCKY = 1;
constexpr std::int32_t WEAKER_UNLUCKY = 6;

/// What _side counts with _points left of it.
[[nodiscard]] constexpr std::int32_t Counted(const FightSide& _side, std::int32_t _points) noexcept
{
  return EffectivePoints(_points, _side.dugIn, _side.dugInPoints) + (_points > 0 ? _side.surprisePoints : 0);
}

/// What _side deals its losses with: its strength, and its walls' points beside it.
[[nodiscard]] constexpr std::int32_t Dealing(const FightSide& _side) noexcept
{
  return _side.points + (_side.dugIn && _side.walled ? _side.dugInPoints : 0);
}

/// What _side counts once _loss has been dealt to it, with _left of its points standing: its walls
/// hold on without its ships, less what of the loss its ships could not take.
[[nodiscard]] constexpr std::int32_t Standing(const FightSide& _side, std::int32_t _left, std::int32_t _loss) noexcept
{
  if (_left > 0 || !_side.dugIn || !_side.walled)
  {
    return Counted(_side, _left);
  }
  return std::max(0, _side.points + _side.dugInPoints - _loss);
}

} // namespace

FightResult Fight(const FightSide& _first, const FightSide& _second, std::int32_t _die) noexcept
{
  const std::int32_t first = Counted(_first, _first.points);
  const std::int32_t second = Counted(_second, _second.points);

  const std::int32_t firstDeals = Dealing(_first);
  const std::int32_t secondDeals = Dealing(_second);

  // At double strength the stronger side wins outright, and loses half the loser's strength.
  if (first >= 2 * second)
  {
    return {std::max(0, _first.points - secondDeals / 2), 0, true, true, secondDeals / 2, second};
  }
  if (second >= 2 * first)
  {
    return {0, std::max(0, _second.points - firstDeals / 2), false, true, first, firstDeals / 2};
  }

  // Otherwise each loses half the other's strength, and at least a point; the die adds one more to
  // the stronger side on a 1, and to the weaker on a 6.
  std::int32_t firstLoss = std::max(1, secondDeals / 2);
  std::int32_t secondLoss = std::max(1, firstDeals / 2);
  if (first != second && (_die == STRONGER_UNLUCKY || _die == WEAKER_UNLUCKY))
  {
    const bool firstUnlucky = (_die == STRONGER_UNLUCKY) == (first > second);
    ++(firstUnlucky ? firstLoss : secondLoss);
  }

  FightResult result;
  result.firstLeft = std::max(0, _first.points - firstLoss);
  result.secondLeft = std::max(0, _second.points - secondLoss);
  result.firstLoss = firstLoss;
  result.secondLoss = secondLoss;
  const std::int32_t firstStanding = Standing(_first, result.firstLeft, firstLoss);
  const std::int32_t secondStanding = Standing(_second, result.secondLeft, secondLoss);
  result.firstHolds = firstStanding != secondStanding ? firstStanding > secondStanding : !_second.thereFirst || _first.thereFirst;
  return result;
}

std::int32_t ThrowDie(NeuronCore::Random& _random) noexcept
{
  return 1 + static_cast<std::int32_t>(_random.Below(DIE_FACES));
}

} // namespace CommonLogic
