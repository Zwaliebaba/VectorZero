#pragma once

#include "Catalogue.h"
#include "Ids.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What a situation is about, which an order that answers it names as its premise (D41).
struct SituationSubject
{
  SituationKind kind = SituationKind::UnknownContactInbound;

  /// A settlement's body for the first three kinds; a convoy for convoy threatened; a store for
  /// supply low.
  std::uint32_t subject = 0;

  [[nodiscard]] friend constexpr bool operator==(const SituationSubject&, const SituationSubject&) noexcept = default;
};

/// One situation a region's governor has raised (MvpPlan 3.11): when, by when it must be answered,
/// and what was done. Reported to the seat whenever any of that changes.
struct Situation
{
  std::uint32_t id = 0; // the region's own count, given out in order
  SituationSubject about;

  /// For unknown contact inbound, the contact: one situation for each contact and settlement.
  std::optional<ForceId> contact;

  SimTime opened;

  /// When the governor applies doctrine if no order has come. Empty while it waits on something
  /// else: relief when the clock starts waits for the clock.
  std::optional<SimTime> actBy;

  std::optional<Response> applied; // what was done, by doctrine or by order
  bool byOrder = false;
  std::optional<SimTime> ended;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
