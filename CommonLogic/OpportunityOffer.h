#pragma once

#include "Ids.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// The kinds of opportunity the world offers (D120, Game/Outpost-Modules.md 3.1), in the order of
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
  // A trader's offer, taken: the universe's index of the ship it called (D140).
  std::optional<std::uint32_t> trader;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const OpportunityOffer&, const OpportunityOffer&) noexcept = default;
};

/// What a taken trader's offer came to when the trader's ship docked (D125, D140): the goods it
/// brought and took, in tenths, or nothing when the stores could not pay then.
struct TradeOutcome
{
  SimTime docked;
  bool traded = false;
  std::int64_t gotMaterialsTenths = 0;
  std::int64_t gotPropellantTenths = 0;
  std::int64_t gaveMaterialsTenths = 0;
  std::int64_t gavePropellantTenths = 0;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const TradeOutcome&, const TradeOutcome&) noexcept = default;
};

/// One opportunity as the seat hears of it (D120, ADR-033): offered, answered, expired, carried out
/// or lapsed at the region, and, for a trader's offer, its trade when the ship docks. Each report
/// says all it knows, so the seat keeps the one that says the most.
struct OpportunityReport
{
  std::uint32_t opportunity = 0; // the stream's index of it, which a TakeOpportunity or DeclineOpportunity order names
  PlaceId region;                // the region that carries out a taking, to which the seat's answer is sent
  OpportunityOffer offer;
  std::optional<TradeOutcome> trade;

  /// How far along it is: offered, then answered or expired, then carried out or lapsed, then traded.
  /// A report that says less than the one held is out of date, whenever it arrives.
  [[nodiscard]] std::int32_t Progress() const noexcept;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const OpportunityReport&, const OpportunityReport&) noexcept = default;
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
