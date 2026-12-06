#pragma once

#include "Catalogue.h"
#include "Fight.h"
#include "PlaceView.h"
#include "Situation.h"
#include "StarSystem.h"

#include <array>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

// "Compare outcomes" (Interface.md 5.11, 13.4): for each answer to a situation, what the catalogue's
// rules say from what the seat knows. Nothing here needs a die, and nothing predicts who would win a
// fight: the rules decide that by dice (MvpPlan section 13).

/// What a comparison is read from: what the seat knows of the place, its region and the contact.
struct CompareInputs
{
  SituationKind situation = SituationKind::UnknownContactInbound;
  AcceptedOdds limit = DEFAULT_ACCEPTED_ODDS; // the region's, as the seat knows it
  std::optional<std::int32_t> guardPoints;    // the threatened place's own forces, as last heard
  std::optional<std::int32_t> reservePoints;  // the forces at the region's governor, as last heard
  std::optional<std::int32_t> enemyLowPoints; // the contact's band; none when it was not seen burning
  std::optional<std::int32_t> enemyHighPoints;
  std::optional<std::int64_t> buyOffPriceTenths; // what buying the raiders off costs, as the governor last reported it
};

/// One answer, by the rows the comparison has.
struct AnswerComparison
{
  Response response = Response::StandTo;

  std::int32_t leavingPoints = 0; // what leaves the place or the region's reserve

  /// What would fight, as the governor counts it, with the dug-in point where it counts. None when
  /// the answer fights nothing.
  std::optional<std::int32_t> ownPoints;
  bool dugIn = false;

  /// Whether it would fight at the region's limit, by the rule a governor applies (section 13). None
  /// when nothing fights, or when the contact's band is not known.
  std::optional<bool> wouldFight;

  /// What it costs: buying raiders off at the price the governor last reported, in whole materials
  /// rounded up, and none where it reported none; buying propellant at the trader's price.
  std::optional<std::int64_t> priceMaterials;
  std::optional<std::int64_t> outputPercent;  // what the place or the region makes while it lasts
  std::optional<std::int64_t> deliveredUnits; // what a delivery brings
};

/// The points a governor counts a contact at: the middle of its band, and at least one. A contact
/// whose band is not known counts as none.
[[nodiscard]] constexpr std::int32_t BandPointsOf(std::int32_t _lowPoints, std::int32_t _highPoints) noexcept
{
  return (_lowPoints + _highPoints) / 2 > 1 ? (_lowPoints + _highPoints) / 2 : 1;
}

/// The three answers to _inputs.situation, the governor's default first, each as the rules read it.
[[nodiscard]] std::array<AnswerComparison, RESPONSES_PER_SITUATION> CompareAnswers(const CompareInputs& _inputs);

/// What the seat's _view knows for a comparison of _situation, a situation of _region: the forces
/// last reported docked at the place it is about and at _governor, the band of its contact when it
/// was last seen burning, the buy-off price the governor reported with it, and the region's _limit
/// as the seat knows it.
[[nodiscard]] CompareInputs CompareInputsFor(const PlaceView& _view, const Situation& _situation, BodyId _governor, AcceptedOdds _limit);

} // namespace CommonLogic
