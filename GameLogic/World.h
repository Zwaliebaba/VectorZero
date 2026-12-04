#pragma once

#include "EventQueue.h"
#include "Flight.h"
#include "Ids.h"
#include "Message.h"
#include "Order.h"
#include "PlaceView.h"
#include "Random.h"
#include "Sensing.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

/// A force as it truly is: whose it is, how strong, and where it is or is going.
struct Force
{
  CommonLogic::EmpireId empire;
  std::int32_t strengthPoints = 0;
  CommonLogic::BodyId body; // where it is docked; while it has a flight, where the flight left from
  std::optional<CommonLogic::Flight> flight;

  /// Where the band of strength another empire sees sits round the truth, in points: drawn from the
  /// run's generator the first time it is seen burning, and the same at every sighting after (D52).
  std::optional<std::int32_t> strengthOffsetPoints;
};

/// Where a force is, how it moves, and how bright it is, at one moment.
struct ForceState
{
  CommonLogic::Vec2 positionMeters;
  CommonLogic::Vec2 velocityMetersPerSecond;
  CommonLogic::Vec2 accelerationMetersPerSecondSquared;
  CommonLogic::DrivePhase phase = CommonLogic::DrivePhase::Docked;
  CommonLogic::Brightness brightness = CommonLogic::Brightness::Coasting;
};

/// A contact a sensor has in view: how it was seen at the last sweep, and the burn it last
/// reported. A sweep sends a report only when the burn changes.
struct Sighting
{
  CommonLogic::ForceId force;
  CommonLogic::TrackReport lastSeen;
  CommonLogic::Brightness reportedBrightness = CommonLogic::Brightness::Coasting;
  bool reportedBraking = false;
};

struct Sensor
{
  CommonLogic::EmpireId empire;
  CommonLogic::BodyId body;
  CommonLogic::PlaceId region; // the region whose view its reports go to
  CommonLogic::SensorReach reach;
  std::vector<Sighting> inView; // in the order of their forces
};

/// The values are saved, so they are never renumbered.
enum class PlaceKind : std::uint8_t
{
  Region = 0, // a region's governor: the view its local commanders read
  Seat = 1,   // where a ruler is: the view the player reads
  Command = 2 // a force's commander, aboard it: it can be sent orders
};

/// A place that keeps a view (MvpPlan 3.5): at a body, or aboard a force.
struct Place
{
  PlaceKind kind = PlaceKind::Region;
  CommonLogic::EmpireId empire;
  CommonLogic::BodyId body; // where it is, unless it is aboard a force
  std::optional<CommonLogic::ForceId> aboard;
  std::vector<std::uint32_t> pools; // a region's stores, which its governor reports on
  CommonLogic::PlaceView view;
};

/// The truth of the world: its forces, its sensors, its places and the messages between them
/// (MvpPlan 3.5). It is internal to GameLogic; the client half reads only the views of its places,
/// which change only when a message reaches them.
///
/// The star system is the build's, not the save's: there is one, Arden, and a world loaded from a
/// save is in it.
class World
{
public:
  World();

  [[nodiscard]] const CommonLogic::StarSystem& System() const noexcept
  {
    return m_system;
  }

  // ── Building the world ──────────────────────────────────────────────────────────────────────────

  CommonLogic::ForceId AddForce(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints, CommonLogic::BodyId _body);

  /// A force already in flight. Nothing, and no force, when the flight cannot be planned.
  std::optional<CommonLogic::ForceId> AddForceInFlight(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints,
                                                       CommonLogic::BodyId _from, CommonLogic::BodyId _to, CommonLogic::SimTime _departure,
                                                       const CommonLogic::FlightProfile& _profile);

  CommonLogic::PlaceId AddRegion(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body);

  /// A seat at _body, or aboard _aboard when it is given. Nothing for a force that does not exist.
  /// The seat starts knowing its empire's forces as they are at _now: in the MVP it is set up before
  /// the run begins.
  std::optional<CommonLogic::SeatId> AddSeat(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body,
                                             std::optional<CommonLogic::ForceId> _aboard, CommonLogic::SimTime _now);

  /// The commander of _force, a place that can be sent orders. Nothing for a force that does not
  /// exist.
  std::optional<CommonLogic::PlaceId> AddCommand(CommonLogic::ForceId _force);

  /// Puts _pool in the keeping of _region, whose governor reports on it. False for a place that is
  /// not a region.
  bool AssignPool(CommonLogic::PlaceId _region, std::uint32_t _pool);

  /// A sensor at _body that reports to _region, with its first sweep at _now. Every place of its
  /// empire learns its cover at once: in the MVP the sensors are built before the run begins.
  /// Nothing for a place that is not a region of the same empire.
  std::optional<CommonLogic::SensorId> AddSensor(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, CommonLogic::PlaceId _region,
                                                 const CommonLogic::SensorReach& _reach, CommonLogic::SimTime _now, EventQueue& _queue);

  // ── Reading the truth ───────────────────────────────────────────────────────────────────────────

  [[nodiscard]] std::size_t ForceCount() const noexcept
  {
    return m_forces.size();
  }
  [[nodiscard]] std::size_t SensorCount() const noexcept
  {
    return m_sensors.size();
  }
  [[nodiscard]] std::size_t PlaceCount() const noexcept
  {
    return m_places.size();
  }
  [[nodiscard]] std::size_t SeatCount() const noexcept
  {
    return m_seats.size();
  }
  [[nodiscard]] std::size_t MessagesInFlight() const noexcept
  {
    return m_messages.size();
  }

  /// Every message sent since the run began, delivered or not.
  [[nodiscard]] std::uint64_t MessagesSent() const noexcept
  {
    return m_nextMessageId;
  }

  [[nodiscard]] const Force& ForceAt(CommonLogic::ForceId _force) const
  {
    return m_forces.at(_force.index);
  }
  [[nodiscard]] const Sensor& SensorAt(CommonLogic::SensorId _sensor) const
  {
    return m_sensors.at(_sensor.index);
  }
  [[nodiscard]] const Place& PlaceAt(CommonLogic::PlaceId _place) const
  {
    return m_places.at(_place.index);
  }
  [[nodiscard]] CommonLogic::PlaceId SeatPlace(CommonLogic::SeatId _seat) const
  {
    return m_seats.at(_seat.index);
  }
  [[nodiscard]] std::span<const std::uint32_t> PoolsOf(CommonLogic::PlaceId _place) const
  {
    return m_places.at(_place.index).pools;
  }

  /// _force as a report from its own side gives it.
  [[nodiscard]] CommonLogic::ForceReport ForceReportOf(CommonLogic::ForceId _force) const;

  [[nodiscard]] ForceState ForceStateAt(CommonLogic::ForceId _force, double _timeSeconds) const;

  /// Where _force is at _timeSeconds: the position of ForceStateAt, without the rest of its state.
  [[nodiscard]] CommonLogic::Vec2 ForcePositionAt(CommonLogic::ForceId _force, double _timeSeconds) const;
  [[nodiscard]] CommonLogic::Vec2 PlacePositionAt(CommonLogic::PlaceId _place, double _timeSeconds) const;

  /// The messages on their way, in the order they were sent.
  [[nodiscard]] const std::vector<CommonLogic::Message>& Messages() const noexcept
  {
    return m_messages;
  }

  // ── Events (MvpPlan 3.4) ────────────────────────────────────────────────────────────────────────

  /// One sweep of _sensor at _now: each contact of another empire, seen where its light left it,
  /// and a report to the sensor's region of each that has come into view, changed its burn or gone.
  /// The next sweep is scheduled SENSOR_SWEEP_SECONDS on.
  void Sweep(CommonLogic::SensorId _sensor, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
             NeuronCore::Random& _random);

  /// The message _messageId reaches _place at _now. A region passes a track change on to every seat
  /// of its empire.
  void Deliver(CommonLogic::PlaceId _place, std::uint64_t _messageId, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths,
               EventQueue& _queue);

  /// Whether _messageId is on its way to _place.
  [[nodiscard]] bool IsOnItsWay(CommonLogic::PlaceId _place, std::uint64_t _messageId) const noexcept;

  // ── Orders (MvpPlan 3.5) ────────────────────────────────────────────────────────────────────────

  /// The four moments of _request if _seat sent it at _now, worked out from what the seat knows:
  /// where it is itself, where a body must be, and where a force is on the plan the seat last heard
  /// of. Nothing for a recipient that is not a governor or a commander of the seat's empire, or a
  /// force the seat has heard nothing of.
  [[nodiscard]] std::optional<CommonLogic::OrderMoments> Draft(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request,
                                                               CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths) const;

  /// Sends _request from _seat at _now, and records it in the seat's view with its drafted moments.
  /// Its id, or nothing when Draft would give nothing.
  std::optional<std::uint64_t> Submit(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request, CommonLogic::SimTime _now,
                                      std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// _place carries out _orderId at _now, and reports to the seat that sent it, with _pools as its
  /// stores stand.
  void CarryOut(CommonLogic::PlaceId _place, std::uint64_t _orderId, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths,
                EventQueue& _queue, std::span<const CommonLogic::PoolReport> _pools);

  /// Whether _place is carrying out _orderId.
  [[nodiscard]] bool IsCarryingOut(CommonLogic::PlaceId _place, std::uint64_t _orderId) const noexcept;
  [[nodiscard]] std::size_t OrdersBeingCarriedOut() const noexcept
  {
    return m_carrying.size();
  }

  // ── Saving (ADR-006) ────────────────────────────────────────────────────────────────────────────

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// What a loaded world must satisfy beyond its bytes reading cleanly: every name it holds names
  /// something that exists, and nothing has been sent from the future.
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now) const;

private:
  void Send(const CommonLogic::MessagePayload& _payload, CommonLogic::Vec2 _fromMeters, std::optional<CommonLogic::PlaceId> _sender,
            CommonLogic::PlaceId _recipient, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// The report of _force as _sensor sees it in the light that left it at _lightLeft. The first time
  /// the force is seen burning, its band of strength is drawn.
  [[nodiscard]] CommonLogic::TrackReport Observe(CommonLogic::SensorId _sensor, CommonLogic::ForceId _force,
                                                 CommonLogic::SimTime _lightLeft, const ForceState& _state, NeuronCore::Random& _random);

  /// The cover of every sensor of _empire.
  [[nodiscard]] std::vector<CommonLogic::SensorCover> CoverOf(CommonLogic::EmpireId _empire) const;

  CommonLogic::StarSystem m_system;
  std::vector<Force> m_forces;
  std::vector<Sensor> m_sensors;
  std::vector<Place> m_places;
  std::vector<CommonLogic::PlaceId> m_seats;
  std::vector<CommonLogic::Message> m_messages; // on their way, in the order of their ids
  std::uint64_t m_nextMessageId = 0;
  std::vector<CommonLogic::Order> m_carrying; // landed and not yet done, in the order of their ids
  std::uint64_t m_nextOrderId = 0;
};

} // namespace GameLogic
