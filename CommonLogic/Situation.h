#pragma once

#include "Catalogue.h"
#include "Ids.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Vec2.h"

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

/// The reading an inbound contact's situation was raised from, as the governor held it: when its
/// light left the contact, where the contact was then, and how it burned. It travels with every
/// report of the situation, so a seat far from the region reads what the governor saw, and a report
/// of applied doctrine can say what the other answers would have done from it (D41; the owner's
/// answer of 5 December 2026).
struct Observation
{
  SimTime lightLeft;
  Vec2 positionMeters;
  Brightness brightness = Brightness::Coasting;
  bool braking = false;
};

/// One situation a region's governor has raised (MvpPlan 3.11): when, by when it must be answered,
/// and what was done. Reported to the seat whenever any of that changes.
/// A convoy's passage as the governor that raised a situation about it knew it: where it loaded,
/// where it is bound and when it left. It is what names the convoy to the seat, "the Pale
/// Harbor–Halla convoy" (the owner's decision of 5 December 2026).
struct ConvoyPassage
{
  BodyId from;
  BodyId to;
  SimTime departure;
};

struct Situation
{
  std::uint32_t id = 0; // the region's own count, given out in order
  SituationSubject about;

  /// For unknown contact inbound, the contact: one situation for each contact and settlement.
  std::optional<ForceId> contact;
  std::optional<Observation> observation; // for unknown contact inbound, the reading it was raised from

  SimTime opened;

  /// When the governor applies doctrine if no order has come. Empty while it waits on something
  /// else: relief when the clock starts waits for the clock.
  std::optional<SimTime> actBy;

  std::optional<Response> applied; // what was done, by doctrine or by order
  bool byOrder = false;
  std::optional<SimTime> ended;
  SituationEnd endedBecause = SituationEnd::Unrecorded; // why it ended, once it has (A-15)

  std::optional<ConvoyPassage> convoy; // convoy threatened: the convoy's passage

  /// A settlement under assault by raiders: what buying them off costs, in tenths of a material, as
  /// the governor priced it when it last reported (D63, D75). None for any other situation.
  std::optional<std::int64_t> buyOffPriceTenths;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
