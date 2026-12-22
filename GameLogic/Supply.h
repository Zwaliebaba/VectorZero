#pragma once

#include "GuardOrders.h"
#include "Ids.h"
#include "Tuning.h"

#include <cstdint>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

/// The supply rule of a region that is not a colony (D148, SB.4): keep so many days of the region's
/// own output, never less than the store's reserve (D216), and send the rest to another region of
/// its empire. A colony's rule is part of its plan (GovernorPlan). A region with neither has no rule,
/// and what is made above its store's limit is lost, as in stage A (D127).
struct SupplyRule
{
  CommonLogic::PlaceId region;
  std::int32_t keepDays = CommonLogic::COLONY_PLAN_KEEP_DAYS;
  CommonLogic::PlaceId sendTo;

  [[nodiscard]] friend bool operator==(const SupplyRule&, const SupplyRule&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A freighter's cargo on its way (SB.4): the convoys that carry it, one for each good it loaded, made
/// one after the other so that their indices run on from the first (ADR-011). The freighter is
/// hauling until the last of them lands, and then docks where they did.
struct Haul
{
  std::uint32_t ship = 0;
  std::uint32_t firstConvoy = 0;
  std::uint8_t convoyCount = 1;

  [[nodiscard]] friend bool operator==(const Haul&, const Haul&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The rule a region that is not a colony has given its guard ships (D433), listed once a region.
struct HeldGuardOrders
{
  CommonLogic::PlaceId region;
  CommonLogic::GuardOrders rule;

  [[nodiscard]] friend bool operator==(const HeldGuardOrders&, const HeldGuardOrders&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A guard ship flying with a freighter that is hauling (D433), until the freighter lands.
struct Escort
{
  std::uint32_t guard = 0;
  std::uint32_t freighter = 0;

  [[nodiscard]] friend bool operator==(const Escort&, const Escort&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace GameLogic
