#include "pch.h"

#include "EventQueue.h"

#include "SaveArchive.h"

namespace GameLogic
{

namespace
{

// The smallest an event can be on disk: time, sequence, kind, subject and value.
constexpr std::size_t EVENT_BYTES = 8 + 8 + 1 + 4 + 8;

} // namespace

void EventHandle::Serialize(NeuronCore::SaveArchive& _archive)
{
  time.Serialize(_archive);
  _archive.Value(sequence);
}

std::optional<EventHandle> EventQueue::Schedule(CommonLogic::SimTime _now, CommonLogic::SimTime _time, EventKind _kind,
                                                std::uint32_t _subject, std::int64_t _value)
{
  if (_time < _now)
  {
    return std::nullopt;
  }

  const Event event{_time, m_nextSequence++, _kind, _subject, _value};
  m_events.emplace(KeyOf(event.Handle()), event);
  return event.Handle();
}

bool EventQueue::Cancel(EventHandle _handle)
{
  return m_events.erase(KeyOf(_handle)) != 0;
}

bool EventQueue::Contains(EventHandle _handle) const
{
  return m_events.contains(KeyOf(_handle));
}

std::optional<Event> EventQueue::PopThrough(CommonLogic::SimTime _limit)
{
  if (m_events.empty())
  {
    return std::nullopt;
  }

  const auto next = m_events.begin();
  if (next->second.time > _limit)
  {
    return std::nullopt;
  }

  const Event event = next->second;
  m_events.erase(next);
  return event;
}

std::optional<Event> EventQueue::Find(EventHandle _handle) const
{
  const auto found = m_events.find(KeyOf(_handle));
  if (found == m_events.end())
  {
    return std::nullopt;
  }
  return found->second;
}

void EventQueue::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_nextSequence);

  std::uint64_t count = m_events.size();
  _archive.Count(count, EVENT_BYTES);

  if (!_archive.IsReading())
  {
    for (auto& entry : m_events)
    {
      Event& event = entry.second;
      event.time.Serialize(_archive);
      _archive.Value(event.sequence);
      _archive.Value(event.kind);
      _archive.Value(event.subject);
      _archive.Value(event.value);
    }
    return;
  }

  m_events.clear();
  for (std::uint64_t index = 0; index < count && _archive.IsGood(); ++index)
  {
    Event event;
    event.time.Serialize(_archive);
    _archive.Value(event.sequence);
    _archive.Value(event.kind);
    _archive.Value(event.subject);
    _archive.Value(event.value);

    // A kind this build does not know, a sequence number not yet handed out, or two events under
    // one key: none of them can come from a queue this code saved.
    const bool known = static_cast<std::uint8_t>(event.kind) < EVENT_KIND_COUNT;
    if (!known || event.sequence >= m_nextSequence || !m_events.emplace(KeyOf(event.Handle()), event).second)
    {
      _archive.Fail();
    }
  }
}

} // namespace GameLogic
