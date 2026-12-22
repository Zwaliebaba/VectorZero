#pragma once

#include "SimTime.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

/// What an event does when it fires. Events are plain data, so that a queue can be saved and
/// loaded (ADR-006); the Universe dispatches on the kind. The values are saved, so they are never
/// renumbered: a new kind takes the next number, and a kind that goes is not reused.
enum class EventKind : std::uint8_t
{
  PoolDelivery = 0,     // subject: the pool; value: tenths added, or taken if negative
  PoolRate = 1,         // subject: the pool; value: the new rate, in tenths a day
  PoolLow = 2,          // subject: the pool; the supply alarm, scheduled at its predicted time
  PoolEmpty = 3,        // subject: the pool; scheduled at its predicted time
  SensorSweep = 4,      // subject: the sensor
  MessageDelivery = 5,  // subject: the place it reaches; value: the message's id
  OrderDone = 6,        // subject: the place carrying it out; value: the order's id
  ForceArrives = 7,     // subject: the force; value: its flight's arrival, in ms, so that a flight replaced is not arrived
  SiegeFalls = 8,       // subject: the settlement; value: when its clock started, in ms, so that a clock restarted is not run out
  OutputResumes = 9,    // subject: the settlement; value: when its output was stopped until, in ms
  ActBy = 10,           // subject: the region; value: the situation, applied by doctrine if no order has been
  ResponseApplies = 11, // subject: the region; value: the situation times RESPONSE_SLOTS plus the response
  Reassess = 12,        // subject: the region; when a track's earliest arrival comes within reach
  ShadowMeets = 13,     // subject: the shadow
  ShadowReturns = 14,   // subject: the shadow; value: when it is back, in ms
  Scuttle = 15,         // subject: the settlement; value: when its clock started, in ms
  ConvoyDeparts = 16,   // subject: the convoy; value: its departure, in ms
  ConvoyArrives = 17,   // subject: the convoy; value: its arrival, in ms
  RouteDue = 18,        // subject: the route: its next convoy leaves
  Summary = 19,         // subject: the region: its daily summary (S4.10)
  TraderCalls = 20,     // the trader calls at its ports
  OperationStep = 21,   // subject: the operation; value: the step, as Operation.h numbers them
  BuildDone = 22,       // subject: the region; value: the build, an index into its governor's builds
  ModuleBuilt = 23,     // subject: the outpost; value: the kind of module its build finishes (SA.1)
  ResearchDone = 24,    // subject: the empire; value: the item of research its Lab finishes (SA.2)
  // 25 is unused.
  ShipBuilt = 26,     // subject: the outpost; value: the kind of ship its Shipyard finishes (SA.3)
  ShipArrives = 27,   // subject: the ship; value: its flight's arrival, in ms (SA.3)
  FoundingDone = 28,  // subject: the settler; value: when its founding is done, in ms (SA.3)
  GovernorLooks = 29, // subject: the colony's region: its governor builds by its plan (SB.5)
  RequestHeard = 30,  // subject: the request: its light reaches the seat (SB.6)
  // 31 is free.
  OpportunityArises = 32,      // subject: the opportunity, the next of the stream; value: when, in ms (D120, SA.4)
  OpportunityOffered = 33,     // subject: the opportunity: its light reaches the seat
  OpportunityExpires = 34,     // subject: the opportunity: unanswered, it is gone
  OpportunityAnswerLands = 35, // subject: the opportunity: the seat's taking reaches the region
  GroundStep = 36,             // subject: the home outpost: its ground thins and recovers (C-58, ADR-086)
  GroundMoveEnds = 37,         // subject: the home outpost: a works, or the foot, ends its move (C-58)
  RunEnds = 38,                // subject: the home outpost: a works' run ends; value: when, in ms (C-59, D378)
  RaidLaunch = 39,             // subject: the raiders' base, a body: a raid leaves it, if it still stands
  RaiderBaseStands = 40,       // the raiders' next base stands, after one that fell
  InspectionDone = 41,         // subject: the survey ship; value: when its inspection ends, in ms
  RequestTaken = 42,           // subject: the request: its governor takes it, if no answer has come (D431)
  BuoyLooks = 43,              // subject: the buoy, a ship; value: when its watch ends, in ms (D432)
  ReliefHears = 44,            // subject: a request for reinforcements; value: the region whose guards may go (D433)
};

inline constexpr std::uint8_t EVENT_KIND_COUNT = 45;

/// How ResponseApplies packs a situation and a response into one value.
inline constexpr std::int64_t RESPONSE_SLOTS = 16;

/// Names a scheduled event so that whoever predicted it can cancel it.
struct EventHandle
{
  CommonLogic::SimTime time;
  std::uint64_t sequence = 0;

  [[nodiscard]] friend constexpr bool operator==(const EventHandle&, const EventHandle&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

struct Event
{
  CommonLogic::SimTime time;
  std::uint64_t sequence = 0;
  EventKind kind = EventKind::PoolDelivery;
  std::uint32_t subject = 0;
  std::int64_t value = 0;

  [[nodiscard]] EventHandle Handle() const noexcept
  {
    return {time, sequence};
  }
};

/// The simulation's events in the order they fire: by time, and among events at the same
/// millisecond, by the order they were scheduled in (MvpPlan 3.6, ADR-005).
///
/// The events are a vector sorted with the next to fire at the back, not a std::map: popping is
/// O(1), scheduling and canceling are a binary search and a shift of what lies after, and moving a
/// queue cannot throw. Under MSVC's debug library moving a std::map allocates, so a Universe that
/// held one would have a move constructor that may throw.
class EventQueue
{
public:
  /// Schedules an event at _time. Refused, returning nothing, when _time is before _now: nothing is
  /// scheduled in the past. An event at _now itself fires after those already due then.
  [[nodiscard]] std::optional<EventHandle> Schedule(CommonLogic::SimTime _now, CommonLogic::SimTime _time, EventKind _kind,
                                                    std::uint32_t _subject, std::int64_t _value);

  /// Removes a pending event, so that it does not fire. False when it was not pending.
  bool Cancel(EventHandle _handle);

  [[nodiscard]] bool Contains(EventHandle _handle) const;

  /// Removes and returns the next event, if it is due at or before _limit.
  [[nodiscard]] std::optional<Event> PopThrough(CommonLogic::SimTime _limit);

  [[nodiscard]] std::optional<Event> Find(EventHandle _handle) const;

  [[nodiscard]] std::size_t Size() const noexcept
  {
    return m_events.size();
  }

  /// Whether _predicate holds for every pending event, visited in firing order.
  template <typename Predicate> [[nodiscard]] bool AllOf(const Predicate& _predicate) const
  {
    for (auto event = m_events.rbegin(); event != m_events.rend(); ++event)
    {
      if (!_predicate(*event))
      {
        return false;
      }
    }
    return true;
  }

  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  struct Key
  {
    std::int64_t timeMilliseconds = 0;
    std::uint64_t sequence = 0;

    [[nodiscard]] friend constexpr auto operator<=>(const Key&, const Key&) noexcept = default;
  };

  [[nodiscard]] static Key KeyOf(EventHandle _handle) noexcept
  {
    return {_handle.time.InMilliseconds(), _handle.sequence};
  }

  /// Where an event with _key is, or would go: the first event that fires no later than it.
  [[nodiscard]] std::vector<Event>::iterator PlaceOf(Key _key) noexcept;
  [[nodiscard]] std::vector<Event>::const_iterator PlaceOf(Key _key) const noexcept;

  std::vector<Event> m_events; // the latest first, the next to fire last
  std::uint64_t m_nextSequence = 0;
};

} // namespace GameLogic
