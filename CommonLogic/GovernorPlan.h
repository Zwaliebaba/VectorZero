#pragma once

#include "Ids.h"
#include "Module.h"
#include "Tuning.h"

#include <algorithm>
#include <cstdint>

namespace CommonLogic
{

/// What a governor builds when its project waits (D110, D112, D147): the economy, or the colony's
/// defence. The values are saved, so they are never renumbered.
enum class Dial : std::uint8_t
{
  Grow = 0,
  Arm = 1
};
inline constexpr std::uint8_t DIAL_COUNT = 2;

/// A governed colony's plan (D110, D112): the dial, one named project with the level it is taken to,
/// and the supply rule, which keeps so many days of the colony's own output and sends the rest to a
/// region (D148, D216). The seat sets it by an order that lands after the light delay (D101, SB.5).
/// Every colony starts on the default here (D240). The governor builds by the dial and the project
/// and keeps what the rule keeps; SB.4's freighter ships what lies above it.
struct GovernorPlan
{
  Dial dial = Dial::Grow;
  ModuleKind project = ModuleKind::Mine;
  std::int32_t projectLevel = COLONY_PLAN_PROJECT_LEVEL;
  std::int32_t keepDays = COLONY_PLAN_KEEP_DAYS;
  PlaceId sendTo{}; // the region the surplus is sent to: the colony's home, by default

  [[nodiscard]] friend bool operator==(const GovernorPlan&, const GovernorPlan&) noexcept = default;
};

/// Whether _plan is one a governor can take: a dial, a project's level that its kind has, and one of
/// the supply rule's days (SUPPLY_KEEP_DAYS_CHOICES). Where the surplus goes is the server's to check,
/// against the regions it knows.
[[nodiscard]] inline bool IsValidPlan(const GovernorPlan& _plan) noexcept
{
  return static_cast<std::uint8_t>(_plan.dial) < DIAL_COUNT && static_cast<std::uint8_t>(_plan.project) < MODULE_KIND_COUNT &&
         _plan.projectLevel >= 1 && _plan.projectLevel <= HighestLevel(_plan.project) &&
         std::ranges::find(SUPPLY_KEEP_DAYS_CHOICES, _plan.keepDays) != std::ranges::end(SUPPLY_KEEP_DAYS_CHOICES);
}

/// The days a supply-rule order carries to lift the region's rule (D260): the region then keeps all it
/// makes, as one with no rule does. Only a supply rule takes it; a colony's plan never does.
inline constexpr std::int32_t SUPPLY_RULE_LIFTED_DAYS = 0;

/// Whether _plan is one a supply-rule order may carry (SB.4, D260): a plan a governor can take, or one
/// whose days lift the rule.
[[nodiscard]] inline bool IsValidSupplyRule(const GovernorPlan& _plan) noexcept
{
  GovernorPlan kept = _plan;
  if (kept.keepDays == SUPPLY_RULE_LIFTED_DAYS)
  {
    kept.keepDays = SUPPLY_KEEP_DAYS_CHOICES.front();
  }
  return IsValidPlan(kept);
}

} // namespace CommonLogic
