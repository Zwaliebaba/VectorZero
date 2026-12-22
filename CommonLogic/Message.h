#pragma once

#include "GovernorRequest.h"
#include "Ids.h"
#include "OperationPlan.h"
#include "OpportunityOffer.h"
#include "OutpostReport.h"
#include "Order.h"
#include "Report.h"
#include "ResearchReport.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What one sensor saw of one contact, in the light that left it at lightLeft (MvpPlan 3.4). A
/// sensor sends one when a contact comes into its view, changes its burn, or leaves its view.
struct TrackReport
{
  ForceId contact;
  SensorId sensor;

  /// False when the contact has gone from the sensor's view. The rest is then how it was last seen.
  bool inView = false;

  SimTime lightLeft;   // when the light the sensor saw left the contact: a track's age runs from it
  Vec2 positionMeters; // the retarded position: where the contact was then
  Vec2 velocityMetersPerSecond;
  Vec2 accelerationMetersPerSecondSquared; // zero while it coasts
  Brightness brightness = Brightness::Coasting;
  bool braking = false; // burning against its course: it has turned round, and is coming to rest

  /// What is seen of a burning contact is its strength times its thrust, so its strength is known
  /// within a point either way (D52). Both are zero for a coasting contact, which shows neither.
  std::int32_t strengthLowPoints = 0;
  std::int32_t strengthHighPoints = 0;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A far region's daily summary (S4.10): the last report of each track it heard of since its last
/// summary, and its stores as they stand.
struct Summary
{
  SimTime asOf;
  std::vector<TrackReport> tracks; // in the order of their contacts, and of their sensors within one
  std::vector<PoolReport> pools;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What a message carries, in the order of MessagePayload's alternatives. The values are saved, so
/// they are never renumbered: a new kind is appended to both.
enum class MessageKind : std::uint8_t
{
  TrackChange = 0,
  Order = 1,
  Acknowledgement = 2,
  DetailReport = 3,
  LastTransmission = 4,
  OrderResult = 5,
  SettlementReport = 6,
  Identification = 7,
  SituationReport = 8,
  Summary = 9,
  OperationReport = 10,
  OutpostReport = 11, // SA.5 (ADR-034)
  SurveyReport = 12,  // SA.3 (ADR-032)
  // D120, D140 (ADR-033)
  OpportunityReport = 13,
  ResearchReport = 14,   // the Lab's queue, to the seats (ADR-031, "research orders")
  RequestReport = 15,    // a colony governor's request, to the seat it asks (SB.6, ADR-061)
  RaidSourceReport = 16, // where raiders fly from, to the seats (D418, ADR-090)
  DiscoveryReport = 17,  // a record of the missing radio found, to the seats
};

using MessagePayload = std::variant<TrackReport, Order, Acknowledgement, DetailReport, LastTransmission, OrderResult, SettlementReport,
                                    Identification, SituationReport, Summary, OperationReport, OutpostReport, SurveyReport,
                                    OpportunityReport, ResearchReport, RequestReport, RaidSourceReport, DiscoveryReport>;

inline constexpr std::uint8_t MESSAGE_KIND_COUNT = static_cast<std::uint8_t>(std::variant_size_v<MessagePayload>);

/// Every deed is a message (D15): it leaves a place at a time, crosses the light delay, and lands
/// where it is going as an event (MvpPlan 3.4).
struct Message
{
  std::uint64_t id = 0;

  /// The place that sent it. Empty for a report a sensor sent to its own region; the report names
  /// the sensor.
  std::optional<PlaceId> sender;
  PlaceId recipient;

  SimTime emitted;
  Vec2 emittedMeters;
  SimTime arrival;

  MessagePayload payload;

  [[nodiscard]] MessageKind Kind() const noexcept
  {
    return static_cast<MessageKind>(payload.index());
  }

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
