#pragma once

#include "Ids.h"
#include "Message.h"
#include "Order.h"
#include "Report.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Track.h"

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

/// An order the seat sent: the moments it was drafted with, and those it has heard so far.
struct OrderRecord
{
  Order order;
  OrderMoments drafted;
  std::optional<SimTime> acknowledged; // when the acknowledgement reached the seat
  std::optional<SimTime> resultKnown;  // when the report that it was done reached the seat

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

/// The last report heard on one of the player's pools.
struct LastTransmissionReading
{
  LastTransmission transmission;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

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

  /// An order the seat has just sent, with the moments it was drafted with.
  void Record(const Order& _order, const OrderMoments& _drafted);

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

  /// Where _track puts its contact at _at, by the one rule, against the place's cover.
  [[nodiscard]] TrackAssessment Assess(const Track& _track, SimTime _at, const StarSystem& _system) const;

  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  void Receive(const Acknowledgement& _acknowledgement, SimTime _received);
  void Receive(const DetailReport& _report, SimTime _received);
  void Receive(const LastTransmission& _transmission, SimTime _received);

  std::vector<Track> m_tracks;
  std::vector<SensorCover> m_cover;
  std::vector<OrderRecord> m_orders;  // in the order of their ids
  std::vector<ForceReading> m_forces; // in the order of their forces
  std::vector<PoolReading> m_pools;   // in the order of their pools
  std::vector<LastTransmissionReading> m_lastTransmissions;
};

} // namespace CommonLogic
