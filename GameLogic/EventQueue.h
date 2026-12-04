#pragma once

#include "SimTime.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>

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
  PoolDelivery = 0, // subject: the pool; value: tenths added, or taken if negative
  PoolRate = 1,     // subject: the pool; value: the new rate, in tenths a day
  PoolLow = 2,      // subject: the pool; the supply alarm, scheduled at its predicted time
  PoolEmpty = 3,    // subject: the pool; scheduled at its predicted time
};

inline constexpr std::uint8_t EVENT_KIND_COUNT = 4;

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
    for (const auto& entry : m_events)
    {
      if (!_predicate(entry.second))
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

  std::map<Key, Event> m_events;
  std::uint64_t m_nextSequence = 0;
};

} // namespace GameLogic
