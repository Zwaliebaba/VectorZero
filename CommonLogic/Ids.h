#pragma once

#include <compare>
#include <cstdint>

namespace CommonLogic
{

// The names the two halves of the game share for things in the world. Each is an index into the
// list that holds the thing, given out in order and never reused, and each is saved as its index.

/// An empire: the player's, or the raiders'.
struct EmpireId
{
  std::uint8_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const EmpireId&, const EmpireId&) noexcept = default;
};

/// A force. To another empire it is a contact, and goes by the same name: in the MVP a contact
/// seen again after it was lost is known to be the one that was lost.
struct ForceId
{
  std::uint16_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const ForceId&, const ForceId&) noexcept = default;
};

struct SensorId
{
  std::uint16_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const SensorId&, const SensorId&) noexcept = default;
};

/// A place that keeps a view of the world: a region, or a seat (MvpPlan 3.5).
struct PlaceId
{
  std::uint16_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const PlaceId&, const PlaceId&) noexcept = default;
};

/// A seat from which a ruler reads and orders. There is one in the MVP; a second is data.
struct SeatId
{
  std::uint16_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const SeatId&, const SeatId&) noexcept = default;
};

} // namespace CommonLogic
