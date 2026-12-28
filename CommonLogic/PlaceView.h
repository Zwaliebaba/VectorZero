#pragma once

#include "Chronicle.h"
#include "Ids.h"
#include "Message.h"
#include "Order.h"
#include "Report.h"
#include "Sensing.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Track.h"

#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// A mark of an operation that has passed its time unfilled: "overdue: no word since Tuesday
/// 14:00" (D40).
struct Overdue
{
  OperationMoment moment = OperationMoment::Leaves;
  SimTime due;
  SimTime noWordSince; // the last time anything of the order reached the seat, or when it was sent
};

/// An order the seat sent: the moments it was drafted with, and those it has heard so far. An
/// operation also carries the marks the seat expects, each filled when its word arrives.
struct OrderRecord
{
  Order order;
  OrderMoments drafted;
  std::optional<SimTime> acknowledged;            // when the acknowledgement reached the seat
  std::optional<SimTime> resultKnown;             // when the report that it was done reached the seat
  bool lapsed = false;                            // it reached its recipient after its premise had gone, or could not be done (D41)
  std::optional<BuildRefusal> refusal;            // a build order refused when it landed, and why (ADR-034)
  std::optional<ShipRefusal> shipRefusal;         // a BuildShip refused when it landed, and why (SA.3)
  std::optional<SendRefusal> sendRefusal;         // a SendShip refused when it landed, and why (SA.3)
  std::vector<Expectation> expected;              // an operation's marks, in the order of their moments
  std::optional<ResearchRefusal> researchRefusal; // a StartResearch refused when it landed, and why (ADR-031)

  /// The first mark not yet filled, or nothing when every one has been: the desk's "next report due".
  [[nodiscard]] const Expectation* NextExpected() const noexcept;

  /// The first mark whose word is due before _now and has not come, or nothing. A mark is overdue
  /// once its time has passed, not at it.
  [[nodiscard]] std::optional<Overdue> OverdueAt(SimTime _now) const noexcept;

  /// The last time anything of this order reached the seat, or when it was sent.
  [[nodiscard]] SimTime LastWord() const noexcept;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The last report heard on one of the player's own forces, and how old it is.
struct ForceReading
{
  ForceReport report;
  SimTime asOf;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

struct LastTransmissionReading
{
  LastTransmission transmission;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The last report heard from one of the empire's settlements.
/// The last report of one of the empire's outposts, and when it reached the place (ADR-034).
struct OutpostReading
{
  OutpostReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

struct SettlementReading
{
  SettlementReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What a shadow saw of one contact.
struct IdentificationReading
{
  Identification identification;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The last report heard of one situation of one region.
struct SituationReading
{
  SituationReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The last survey heard of one body (SA.3).
struct SurveyReading
{
  SurveyReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The report that says the most of one opportunity (D120, ADR-033), and when it arrived.
struct OpportunityReading
{
  OpportunityReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A request a colony's governor sent the seat, and when it arrived (SB.6, ADR-061).
struct RequestReading
{
  RequestReport report;
  SimTime received; // when the request was heard
  SimTime told;     // when word came that its governor took it, where it did (D431); it is saved only then

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// Where raiders fly from, as the raid seen last showed it, and when it was first heard of (D418, ADR-090).
struct RaidSourceReading
{
  RaidSourceReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A record of the missing radio, as the place first heard it, and when. It is kept for good.
struct DiscoveryReading
{
  DiscoveryReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The latest report of the empire's research, and when it reached the place (ADR-031, "research
/// orders").
struct ResearchReading
{
  ResearchReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The last report heard on one of the player's pools.
struct PoolReading
{
  PoolReport report;
  SimTime asOf;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What one place knows: a region's, or a seat's (MvpPlan 3.5). It changes only when a message
/// reaches the place, so it holds what has reached it and nothing more. Its tracks are kept in the
/// order of their contacts, so that two views that heard the same things are the same bytes.
class PlaceView
{
public:
  /// The sensors of the place's empire, against which its tracks are assessed.
  void SetCover(std::vector<SensorCover> _cover)
  {
    m_cover = std::move(_cover);
  }
  [[nodiscard]] std::span<const SensorCover> Cover() const noexcept
  {
    return m_cover;
  }

  /// A report that reached the place at _received. It replaces what the same sensor said of the
  /// same contact before, unless that was seen later: two reports can arrive out of the order in
  /// which they were seen, when they came by different paths.
  void Receive(const TrackReport& _report, SimTime _received);

  /// Whatever _message carries, as it reaches the place at _received. An order is not something a
  /// view holds: the place it lands at carries it out.
  void Receive(const Message& _message, SimTime _received);

  /// A report on one of the player's own forces as of _asOf. A report older than the one held is
  /// dropped.
  void Receive(const ForceReport& _report, SimTime _asOf, SimTime _received);

  /// An order the seat has just sent, with the moments it was drafted with and, for an operation,
  /// the marks it expects.
  void Record(const Order& _order, const OrderMoments& _drafted, std::vector<Expectation> _expected = {});

  [[nodiscard]] std::span<const Track> Tracks() const noexcept
  {
    return m_tracks;
  }

  /// The track of _contact, or nothing when no report of it has reached the place.
  [[nodiscard]] const Track* Find(ForceId _contact) const noexcept;

  [[nodiscard]] std::span<const OrderRecord> Orders() const noexcept
  {
    return m_orders;
  }
  [[nodiscard]] const OrderRecord* FindOrder(std::uint64_t _order) const noexcept;

  /// The plan of a colony as the seat knows it from its own orders (SB.5): the last plan sent there
  /// that the seat has heard was taken, or the one its governor put in force by taking a request itself
  /// (D431), whichever took hold later; and a plan sent after it whose result the seat has not heard.
  /// No confirmed plan means the colony is on the plan it started on (D240).
  struct PlanKnown
  {
    std::optional<GovernorPlan> confirmed;
    std::optional<GovernorPlan> sent;
  };
  [[nodiscard]] PlanKnown PlanOf(PlaceId _colony) const;
  /// Whether settler _ship, of a base at _home, has the colony's cargo aboard: the seat has sent it to found in
  /// another bound group, and the send was not refused (D146). The server loads it once, at that send.
  [[nodiscard]] bool CarriesColonyCargo(std::uint32_t _ship, const StarSystem& _system, BodyId _home) const;
  /// The supply rule of a region that is not a colony, home's (D148, SB.4), as the seat knows it from
  /// its own rule orders, read as PlanOf reads plans: only the plan's days and where the surplus goes
  /// mean anything. No confirmed rule means the region has none and keeps all it makes.
  [[nodiscard]] PlanKnown SupplyRuleOf(PlaceId _region) const;
  /// What a region's guard ships do by themselves (D433), as the seat knows it from its own orders: the
  /// last rule it has heard was taken, none ordered being none; and one sent after it, its result not
  /// yet heard.
  struct GuardsKnown
  {
    GuardOrders inForce;
    std::optional<GuardOrders> sent;
  };
  [[nodiscard]] GuardsKnown GuardOrdersOf(PlaceId _region) const;

  [[nodiscard]] std::span<const ForceReading> OwnForces() const noexcept
  {
    return m_forces;
  }
  [[nodiscard]] const ForceReading* FindForce(ForceId _force) const noexcept;

  [[nodiscard]] std::span<const PoolReading> Pools() const noexcept
  {
    return m_pools;
  }

  /// The last transmissions of the empire's settlements that have reached this place, in the order
  /// they arrived.
  [[nodiscard]] std::span<const LastTransmissionReading> LastTransmissions() const noexcept
  {
    return m_lastTransmissions;
  }

  /// The last report of each settlement that has reported, in the order of their bodies.
  [[nodiscard]] std::span<const SettlementReading> Settlements() const noexcept
  {
    return m_settlements;
  }
  [[nodiscard]] const SettlementReading* FindSettlement(BodyId _settlement) const noexcept;

  /// The last report of each of the empire's outposts that has reported, in the order of the
  /// outposts (ADR-034).
  [[nodiscard]] std::span<const OutpostReading> Outposts() const noexcept
  {
    return m_outposts;
  }
  [[nodiscard]] const OutpostReading* FindOutpost(std::uint32_t _outpost) const noexcept;

  /// What shadows have seen, one for each contact, in the order of the contacts.
  [[nodiscard]] std::span<const IdentificationReading> Identifications() const noexcept
  {
    return m_identifications;
  }
  [[nodiscard]] const IdentificationReading* FindIdentification(ForceId _contact) const noexcept;

  /// The last report of every situation heard of, in the order of their regions and their ids.
  [[nodiscard]] std::span<const SituationReading> Situations() const noexcept
  {
    return m_situations;
  }

  /// The last survey of each body heard of, in the order of the bodies (SA.3, ADR-032).
  [[nodiscard]] std::span<const SurveyReading> Surveys() const noexcept
  {
    return m_surveys;
  }
  [[nodiscard]] const SurveyReading* FindSurvey(BodyId _body) const noexcept;

  /// What the seat has heard of each opportunity, in the order of the stream (D120, ADR-033): of
  /// its reports, the one that says the most, whatever order they arrived in.
  [[nodiscard]] std::span<const OpportunityReading> Opportunities() const noexcept
  {
    return m_opportunities;
  }
  [[nodiscard]] const OpportunityReading* FindOpportunity(std::uint32_t _opportunity) const noexcept;

  /// The requests the colonies' governors have sent the place, in the order they were drafted (SB.6,
  /// ADR-061): the seat answers each by the index its report names.
  [[nodiscard]] std::span<const RequestReading> Requests() const noexcept
  {
    return m_requests;
  }
  [[nodiscard]] const RequestReading* FindRequest(std::uint32_t _request) const noexcept;

  /// The latest report of the empire's research (ADR-031), or nothing while none has reached the
  /// place: until its Lab's queue first changes, or in a view restored from a save written before
  /// research orders.
  [[nodiscard]] const ResearchReading* Research() const noexcept
  {
    return m_research.has_value() ? &*m_research : nullptr;
  }

  /// The bodies raiders were seen to fly from, in the order of the bodies (D418, ADR-090).
  [[nodiscard]] std::span<const RaidSourceReading> RaidSources() const noexcept
  {
    return m_raidSources;
  }
  [[nodiscard]] const RaidSourceReading* FindRaidSource(BodyId _body) const noexcept;

  /// The records of the missing radio the place has heard, in the order of the records, one for each:
  /// the first report of a record is kept, and no later report replaces it or drops it.
  [[nodiscard]] std::span<const DiscoveryReading> Discoveries() const noexcept
  {
    return m_discoveries;
  }
  [[nodiscard]] const DiscoveryReading* FindDiscovery(DiscoveryRecord _record) const noexcept;

  /// What the place has heard happen, where it keeps a chronicle; null where it does not.
  [[nodiscard]] const Chronicle* Chronicled() const noexcept
  {
    return m_chronicle.has_value() ? &*m_chronicle : nullptr;
  }
  /// Starts keeping a chronicle, with what the view still holds the time of: its surveys, raid sources
  /// and discoveries, the fights of its strikes, and the settlements that fell. False when it keeps one.
  bool KeepChronicle();

  /// Where _track puts its contact at _at, by the one rule, against the place's cover.
  [[nodiscard]] TrackAssessment Assess(const Track& _track, SimTime _at, const StarSystem& _system) const;

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// The research reading, which the universe saves apart from the rest of the view, at the end of
  /// its save, so that a save from before research orders reads unchanged (ADR-006).
  void SerializeResearch(NeuronCore::SaveArchive& _archive);

  /// The request readings, which the universe saves with its requests, in format 14's trailing
  /// section, so that a save without them reads unchanged (ADR-061).
  void SerializeRequests(NeuronCore::SaveArchive& _archive);

  /// The raid source readings, which the universe saves last of all, so that a save without them reads
  /// unchanged (ADR-090).
  void SerializeRaidSources(NeuronCore::SaveArchive& _archive);

  /// The discovery readings, which the universe saves last of all, after the raiders' bases, and only where
  /// it keeps the sites they are found at, so that a save without them reads unchanged.
  void SerializeDiscoveries(NeuronCore::SaveArchive& _archive);

  /// The chronicle, which the universe saves last of all, after the discovery readings, and only where a
  /// place keeps one, so that a save without any reads unchanged.
  void SerializeChronicle(NeuronCore::SaveArchive& _archive);

private:
  /// The plans of _kind sent to _recipient, as PlanOf reads them.
  [[nodiscard]] PlanKnown KnownOf(OrderKind _kind, PlaceId _recipient) const;
  void Receive(const Acknowledgement& _acknowledgement, SimTime _received);
  void Receive(const DetailReport& _report, SimTime _received);
  void Receive(const LastTransmission& _transmission, SimTime _received);
  void Receive(const OrderResult& _result, SimTime _received);
  void Receive(const SettlementReport& _report, SimTime _received);
  void Receive(const Identification& _identification, SimTime _received);
  void Receive(const SituationReport& _report, SimTime _received);
  void Receive(const Summary& _summary, SimTime _received);
  void Receive(const OperationReport& _report, SimTime _received);
  void Receive(const OutpostReport& _report, SimTime _received);
  void Receive(const SurveyReport& _report, SimTime _received);
  void Receive(const OpportunityReport& _report, SimTime _received);
  void Receive(const ResearchReport& _report, SimTime _received);
  void Receive(const RequestReport& _report, SimTime _received);
  void Receive(const RaidSourceReport& _report, SimTime _received);
  void Receive(const DiscoveryReport& _report, SimTime _received);
  void Receive(const PoolReport& _report, SimTime _asOf, SimTime _received);

  std::vector<Track> m_tracks;
  std::vector<SensorCover> m_cover;
  std::vector<OrderRecord> m_orders;  // in the order of their ids
  std::vector<ForceReading> m_forces; // in the order of their forces
  std::vector<PoolReading> m_pools;   // in the order of their pools
  std::vector<LastTransmissionReading> m_lastTransmissions;
  std::vector<SettlementReading> m_settlements;         // in the order of their bodies
  std::vector<IdentificationReading> m_identifications; // in the order of their contacts
  std::vector<SituationReading> m_situations;           // in the order of their regions and ids
  std::vector<OutpostReading> m_outposts;               // in the order of the outposts
  std::vector<SurveyReading> m_surveys;                 // in the order of their bodies
  std::vector<OpportunityReading> m_opportunities;      // in the order of the stream
  std::optional<ResearchReading> m_research;            // the latest, by asOf
  std::vector<RequestReading> m_requests;               // in the order of the universe's requests
  std::vector<RaidSourceReading> m_raidSources;         // in the order of their bodies
  std::vector<DiscoveryReading> m_discoveries;          // in the order of their records
  std::optional<Chronicle> m_chronicle;                 // where the place keeps one
};

} // namespace CommonLogic
