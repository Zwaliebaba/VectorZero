#pragma once

#include "Ids.h"
#include "ResponseBudget.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameLogic
{

/// A settlement: its index in the world's list, given out in order and never reused.
struct SettlementId
{
  std::uint16_t index = 0;

  [[nodiscard]] friend constexpr auto operator<=>(const SettlementId&, const SettlementId&) noexcept = default;
};

/// What a settlement adds to one of its region's stores each day, in tenths: positive for what it
/// makes, negative for what it uses (section 12).
struct Share
{
  std::uint32_t pool = 0;
  std::int64_t ratePerDayTenths = 0;
};

/// A settlement of section 12, at a body, in a region (S4.1, S4.3).
struct Settlement
{
  CommonLogic::BodyId body;
  CommonLogic::EmpireId empire;
  CommonLogic::PlaceId region;
  CommonLogic::SettlementKind kind = CommonLogic::SettlementKind::Outpost;
  std::vector<Share> shares;

  /// After a sack it makes nothing until then; what it uses goes on (section 13).
  std::optional<CommonLogic::SimTime> outputStoppedUntil;

  /// When its siege clock started: an attacker is there, and no guard stands in the way.
  std::optional<CommonLogic::SimTime> siegeSince;

  /// It stands to (section 13): what it makes falls to STAND_TO_OUTPUT_PERCENT.
  bool standingTo = false;

  /// A yard builds a point of strength at a time (section 12).
  bool yard = false;

  /// What its guard gains by being dug in: section 13's one point, or at a base what its Defences
  /// give (D97; SA.3, ADR-032). Not saved: the Universe sets it from its outpost, when the outpost
  /// is added, when its Defences rise, and when a save is loaded.
  std::int32_t dugInPoints = CommonLogic::DUG_IN_POINTS;

  /// Whether it is a base, whose Defences are walls that defend it with their dug-in points when
  /// none of its own forces stands outside them (D135). Not saved: set with dugInPoints.
  bool walled = false;

  [[nodiscard]] bool OutputStoppedAt(CommonLogic::SimTime _time) const noexcept
  {
    return outputStoppedUntil.has_value() && _time < *outputStoppedUntil;
  }
};

} // namespace GameLogic
