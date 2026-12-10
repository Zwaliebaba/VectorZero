#pragma once

#include <cstdint>
#include <string_view>

namespace CommonLogic
{

/// A governor's temperament (D111): chosen when the settler that carries the governor is sent (D156).
/// SB.6 makes each a preset of the colony's doctrine defaults and of how readily it asks; until then it
/// is recorded and reported. The values are saved, so they are never renumbered: Steady is 0, which a
/// send order from before the charter reads as.
enum class Temperament : std::uint8_t
{
  Steady = 0,
  Cautious = 1,
  Bold = 2
};
inline constexpr std::uint8_t TEMPERAMENT_COUNT = 3;

/// The temperaments, in the order the send sheet offers them.
inline constexpr Temperament TEMPERAMENTS[] = {Temperament::Cautious, Temperament::Steady, Temperament::Bold};

/// A temperament's word in the logs and on screen: "cautious", "steady", "bold".
[[nodiscard]] constexpr std::string_view TemperamentWord(Temperament _temperament) noexcept
{
  switch (_temperament)
  {
  case Temperament::Cautious:
    return "cautious";
  case Temperament::Bold:
    return "bold";
  case Temperament::Steady:
    break;
  }
  return "steady";
}

} // namespace CommonLogic
