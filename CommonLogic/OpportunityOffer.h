#pragma once

#include "Ids.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

/// The kinds of opportunity the world offers (D120, Overhaul.md 3.1), in the order of
/// OPPORTUNITY_KINDS. The values are saved, so they are never renumbered.
enum class OpportunityKind : std::uint8_t
{
  SurveyFind = 0,             // hours off the research under way
  TraderOffersPropellant = 1, // a trader's ship calls, and sells propellant for materials (D125)
  TraderOffersMaterials = 2,  // a trader's ship calls, and sells materials for propellant (D125)
  Derelict = 3,               // goods, salvaged
  BodyWorthClaiming = 4       // a claim, kept for stage B
};

inline constexpr std::uint8_t OPPORTUNITY_KIND_COUNT = 5;
static_assert(OPPORTUNITY_KINDS.size() == OPPORTUNITY_KIND_COUNT);

/// Where an opportunity stands. The values are saved, so they are never renumbered.
enum class OpportunityState : std::uint8_t
{
  OnItsWay = 0, // it has arisen, and its light has not reached the seat
  Open = 1,     // offered at the seat, and not yet answered or expired
  Taking = 2,   // taken at the seat; the answer is on its way to the region that carries it out
  Taken = 3,    // the answer landed, and was carried out
  Declined = 4, // declined at the seat
  Expired = 5,  // never answered, and gone
  Lapsed = 6    // taken, but the region could not pay when the answer landed
};

inline constexpr std::uint8_t OPPORTUNITY_STATE_COUNT = 7;

/// Why the seat's answer to an opportunity was refused.
enum class OpportunityRefusal : std::uint8_t
{
  NoSuchOpportunity,
  NoSuchSeat,
  NotOpen // not yet offered there, already answered, or expired
};

/// One opportunity of the stream (D120): what it is, where it arose, and its moments. It is offered
/// at the seat when its light arrives there, and expires its kind's hours after that.
struct OpportunityOffer
{
  OpportunityKind kind = OpportunityKind::SurveyFind;
  OpportunityState state = OpportunityState::OnItsWay;
  BodyId origin;                   // where it arose
  SimTime arose;                   // there
  SimTime offered;                 // at the seat, when the light from origin arrives
  SimTime expires;                 // offered plus the kind's expiry
  std::optional<SimTime> answered; // at the seat, when it was taken or declined

  [[nodiscard]] friend bool operator==(const OpportunityOffer&, const OpportunityOffer&) noexcept = default;
};

/// The figures of _kind (3.1).
[[nodiscard]] constexpr const OpportunityTuning& TuningOf(OpportunityKind _kind) noexcept
{
  return OPPORTUNITY_KINDS[static_cast<std::size_t>(_kind)];
}

/// The kind a draw of 0 to 9 names, by the shares of OPPORTUNITY_KINDS taken in order.
[[nodiscard]] constexpr OpportunityKind KindOfShare(std::uint32_t _tenth) noexcept
{
  std::uint32_t below = 0;
  for (std::size_t kind = 0; kind < OPPORTUNITY_KINDS.size(); ++kind)
  {
    below += static_cast<std::uint32_t>(OPPORTUNITY_KINDS[kind].shareTenths);
    if (_tenth < below)
    {
      return static_cast<OpportunityKind>(kind);
    }
  }
  return static_cast<OpportunityKind>(OPPORTUNITY_KIND_COUNT - 1);
}

} // namespace CommonLogic
