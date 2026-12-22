#pragma once

#include "Tuning.h"

#include <cstdint>

namespace CommonLogic
{

/// What a region's guard ships do without an order from the seat (D433): relief, once the Relief
/// standing order is researched, and escort, once Convoy escort is. A region with none ordered keeps
/// its guards where they are.
struct GuardOrders
{
  /// The guards of the base that stay when a colony asks for reinforcements, the others being free to go
  /// to it; RELIEF_OFF, none go.
  std::int32_t reliefKeeps = RELIEF_OFF;
  /// The guards that fly with each freighter that leaves the base loaded, and home when it leaves again.
  std::int32_t escorts = 0;

  [[nodiscard]] constexpr bool Relieves() const noexcept
  {
    return reliefKeeps != RELIEF_OFF;
  }

  [[nodiscard]] friend bool operator==(const GuardOrders&, const GuardOrders&) noexcept = default;
};

/// Whether _rule is one a region can take: its numbers are ones the sheet offers.
[[nodiscard]] constexpr bool IsValidGuardOrders(const GuardOrders& _rule) noexcept
{
  return _rule.reliefKeeps >= RELIEF_OFF && _rule.reliefKeeps <= RELIEF_MOST_KEPT && _rule.escorts >= 0 &&
         _rule.escorts <= ESCORT_MOST_GUARDS;
}

} // namespace CommonLogic
