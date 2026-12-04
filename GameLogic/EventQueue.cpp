#include "pch.h"

#include "EventQueue.h"

#include "SaveArchive.h"

#include <algorithm>

namespace GameLogic
{

namespace
{

// The smallest an event can be on disk: time, sequence, kind, subject and value.
constexpr std::size_t EVENT_BYTES = 8 + 8 + 1 + 4 + 8;

} // namespace

std::vector<Event>::iterator EventQueue::PlaceOf(Key _key) noexcept
{
  return std::lower_bound(m_events.begin(), m_events.end(), _key,
                          [](const Event& _event, Key _wanted) { return KeyOf(_event.Handle()) > _wanted; });
}

std::vector<Event>::const_iterator EventQueue::PlaceOf(Key _key) const noexcept
{
  return std::lower_bound(m_events.begin(), m_events.end(), _key,
                          [](const Event& _event, Key _wanted) { return KeyOf(_event.Handle()) > _wanted; });
}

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
  m_events.insert(PlaceOf(KeyOf(event.Handle())), event);
  return event.Handle();
}

bool EventQueue::Cancel(EventHandle _handle)
{
  const auto place = PlaceOf(KeyOf(_handle));
  if (place == m_events.end() || place->Handle() != _handle)
  {
    return false;
  }
  m_events.erase(place);
  return true;
}

bool EventQueue::Contains(EventHandle _handle) const
{
  return Find(_handle).has_value();
}

std::optional<Event> EventQueue::PopThrough(CommonLogic::SimTime _limit)
{
  if (m_events.empty())
  {
    return std::nullopt;
  }

  const Event event = m_events.back();
  if (event.time > _limit)
  {
    return std::nullopt;
  }

  m_events.pop_back();
  return event;
}

std::optional<Event> EventQueue::Find(EventHandle _handle) const
{
  const auto place = PlaceOf(KeyOf(_handle));
  if (place == m_events.end() || place->Handle() != _handle)
  {
    return std::nullopt;
  }
  return *place;
}

void EventQueue::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_nextSequence);

  std::uint64_t count = m_events.size();
  _archive.Count(count, EVENT_BYTES);

  if (!_archive.IsReading())
  {
    // In firing order (ADR-006), which is the vector back to front.
    for (auto entry = m_events.rbegin(); entry != m_events.rend(); ++entry)
    {
      Event& event = *entry;
      event.time.Serialize(_archive);
      _archive.Value(event.sequence);
      _archive.Value(event.kind);
      _archive.Value(event.subject);
      _archive.Value(event.value);
    }
    return;
  }

  m_events.clear();
  m_events.reserve(static_cast<std::size_t>(count));
  for (std::uint64_t index = 0; index < count && _archive.IsGood(); ++index)
  {
    Event event;
    event.time.Serialize(_archive);
    _archive.Value(event.sequence);
    _archive.Value(event.kind);
    _archive.Value(event.subject);
    _archive.Value(event.value);

    // A kind this build does not know, a sequence number not yet handed out, or an event that does
    // not fire after the one before it: none of them can come from a queue this code saved.
    const bool known = static_cast<std::uint8_t>(event.kind) < EVENT_KIND_COUNT;
    const bool inOrder = m_events.empty() || KeyOf(m_events.back().Handle()) < KeyOf(event.Handle());
    if (!known || event.sequence >= m_nextSequence || !inOrder)
    {
      _archive.Fail();
      continue;
    }
    m_events.push_back(event);
  }

  if (!_archive.IsGood())
  {
    m_events.clear();
    return;
  }
  std::reverse(m_events.begin(), m_events.end());
}

} // namespace GameLogic
