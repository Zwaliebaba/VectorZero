#pragma once

#include <array>
#include <cstdint>

namespace CommonLogic
{

/// The five situations of the catalogue (MvpPlan section 13). Each is raised by a region's governor
/// from what its own view shows. The values are saved, so they are never renumbered.
enum class SituationKind : std::uint8_t
{
  UnknownContactInbound = 0,  // about a settlement, and one contact
  SettlementUnderAssault = 1, // about a settlement whose siege clock runs
  SettlementThreatened = 2,   // about a settlement of the region, answered by the region's reserve
  ConvoyThreatened = 3,       // about a convoy bound for the region
  SupplyLow = 4               // about one of the region's stores
};

inline constexpr std::uint8_t SITUATION_KIND_COUNT = 5;

/// Why a situation ended, as its governor judged it from its own view when it ended it (A-15). The
/// values are saved, in the byte that says whether the situation has ended, so they are never
/// renumbered.
enum class SituationEnd : std::uint8_t
{
  Unrecorded = 0, // ended in a save written before the reason was kept
  Arrived = 1,    // its contact was at the settlement, or the settlement said it was there
  TurnedAway = 2, // its contact moved away, or was no longer bound for the settlement within reach
  Identified = 3, // a shadow named its contact an enemy, unknown no longer, while it was still inbound
  Lost = 4,       // its contact's track went out of all cover, or dark on a line that no longer threatens
  Resolved = 5    // any other end: what raised it no longer holds, as when its contact is known to be no enemy
};

inline constexpr std::uint8_t SITUATION_END_COUNT = 6;

/// The fifteen responses, three to each situation, in the order of section 13's table. The values
/// are saved, so they are never renumbered.
enum class Response : std::uint8_t
{
  StandTo = 0,
  Shadow = 1,
  CoverTheApproach = 2,
  Hold = 3,
  EvacuateAndScuttle = 4,
  BuyThemOff = 5,
  RelieveWhenTheClockStarts = 6,
  RelieveAtOnce = 7,
  Stay = 8,
  PressOn = 9,
  StandOff = 10,
  TurnBack = 11,
  Ration = 12,
  EmergencyRun = 13,
  Buy = 14
};

inline constexpr std::uint8_t RESPONSE_COUNT = 15;
inline constexpr std::uint8_t RESPONSES_PER_SITUATION = 3;

/// The situation _response answers.
[[nodiscard]] constexpr SituationKind SituationOf(Response _response) noexcept
{
  return static_cast<SituationKind>(static_cast<std::uint8_t>(_response) / RESPONSES_PER_SITUATION);
}

/// The responses to _situation, its governor's default first: the one in italics in section 13.
[[nodiscard]] constexpr std::array<Response, RESPONSES_PER_SITUATION> ResponsesTo(SituationKind _situation) noexcept
{
  const auto first = static_cast<std::uint8_t>(static_cast<std::uint8_t>(_situation) * RESPONSES_PER_SITUATION);
  return {static_cast<Response>(first), static_cast<Response>(first + 1), static_cast<Response>(first + 2)};
}

/// What a governor does where its region has no standing answer.
[[nodiscard]] constexpr Response DefaultResponse(SituationKind _situation) noexcept
{
  return ResponsesTo(_situation)[0];
}

} // namespace CommonLogic
