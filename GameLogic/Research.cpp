#include "pch.h"

#include "Research.h"

#include "SaveArchive.h"
#include "Tuning.h"

#include <algorithm>
#include <cstddef>

namespace GameLogic
{

namespace
{

// A queued item on disk: the item and the presence byte of when it is done.
constexpr std::size_t QUEUED_RESEARCH_BYTES = 1 + 1;

[[nodiscard]] constexpr std::size_t IndexOf(CommonLogic::ResearchItem _item) noexcept
{
  return static_cast<std::size_t>(_item);
}

[[nodiscard]] constexpr bool IsItem(CommonLogic::ResearchItem _item) noexcept
{
  return IndexOf(_item) < CommonLogic::RESEARCH_ITEM_COUNT;
}

} // namespace

void QueuedResearch::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(item);
  bool started = done.has_value();
  _archive.Value(started);
  if (_archive.IsReading())
  {
    done.reset();
    if (started && _archive.IsGood())
    {
      done.emplace();
    }
  }
  if (done.has_value())
  {
    done->Serialize(_archive);
  }
  if (!IsItem(item))
  {
    _archive.Fail();
  }
}

bool Research::IsResearched(CommonLogic::ResearchItem _item) const noexcept
{
  return IsItem(_item) && m_researched[IndexOf(_item)];
}

bool Research::IsQueued(CommonLogic::ResearchItem _item) const noexcept
{
  return std::ranges::any_of(m_queue, [&](const QueuedResearch& _queued) { return _queued.item == _item; });
}

std::int32_t Research::ResearchedCount() const noexcept
{
  return static_cast<std::int32_t>(std::ranges::count(m_researched, true));
}

bool Research::IsTreeDone() const noexcept
{
  return ResearchedCount() == CommonLogic::RESEARCH_ITEM_COUNT;
}

std::optional<CommonLogic::ResearchRefusal> Research::RefusalFor(CommonLogic::ResearchItem _item, std::int32_t _labLevel) const noexcept
{
  using CommonLogic::ResearchRefusal;
  if (_labLevel < 1)
  {
    return ResearchRefusal::NoLab;
  }
  if (IsTreeDone())
  {
    return ResearchRefusal::TreeDone;
  }
  if (!IsItem(_item) || IsResearched(_item))
  {
    return ResearchRefusal::Researched;
  }
  if (IsQueued(_item))
  {
    return ResearchRefusal::AlreadyQueued;
  }
  if (const std::optional<CommonLogic::ResearchItem> earlier = CommonLogic::EarlierItem(_item);
      earlier.has_value() && !IsResearched(*earlier) && !IsQueued(*earlier))
  {
    return ResearchRefusal::EarlierNeeded;
  }
  if (_labLevel < CommonLogic::LabLevelFor(_item))
  {
    return ResearchRefusal::LabTooLow;
  }
  if (static_cast<std::int32_t>(m_queue.size()) >= CommonLogic::RESEARCH_QUEUE_SLOTS)
  {
    return ResearchRefusal::QueueFull;
  }
  return std::nullopt;
}

void Research::Enqueue(CommonLogic::ResearchItem _item)
{
  m_queue.push_back({_item, std::nullopt});
}

void Research::StartNext(CommonLogic::SimTime _now, EventQueue& _queue)
{
  if (m_queue.empty() || m_queue.front().done.has_value())
  {
    return;
  }
  QueuedResearch& next = m_queue.front();
  next.done = _now + CommonLogic::ResearchDuration(next.item);
  static_cast<void>(_queue.Schedule(_now, *next.done, EventKind::ResearchDone, m_empire.index, static_cast<std::int64_t>(next.item)));
}

bool Research::AddResearched(CommonLogic::ResearchItem _item)
{
  const std::optional<CommonLogic::ResearchItem> earlier = CommonLogic::EarlierItem(_item);
  if (!IsItem(_item) || IsResearched(_item) || IsQueued(_item) || (earlier.has_value() && !IsResearched(*earlier)))
  {
    return false;
  }
  m_researched[IndexOf(_item)] = true;
  return true;
}

bool Research::Finish(CommonLogic::ResearchItem _item, CommonLogic::SimTime _now)
{
  if (m_queue.empty() || m_queue.front().item != _item || m_queue.front().done != _now)
  {
    return false;
  }
  m_researched[IndexOf(_item)] = true;
  m_queue.erase(m_queue.begin());
  return true;
}

bool Research::Hasten(CommonLogic::SimDuration _by, CommonLogic::SimTime _now, EventQueue& _queue)
{
  if (m_queue.empty() || _by <= CommonLogic::SimDuration{})
  {
    return false;
  }
  QueuedResearch& underWay = m_queue.front();
  if (!underWay.done.has_value())
  {
    return false;
  }
  const CommonLogic::SimTime sooner = *underWay.done - _by;
  const CommonLogic::SimTime done = sooner < _now ? _now : sooner;
  underWay.done = done;
  static_cast<void>(_queue.Schedule(_now, done, EventKind::ResearchDone, m_empire.index, static_cast<std::int64_t>(underWay.item)));
  return true;
}

std::optional<CommonLogic::ResearchCancelRefusal> Research::CancelRefusalFor(CommonLogic::ResearchItem _item) const noexcept
{
  if (!IsQueued(_item))
  {
    return CommonLogic::ResearchCancelRefusal::NotQueued;
  }
  if (std::ranges::any_of(m_queue, [&](const QueuedResearch& _queued) { return CommonLogic::EarlierItem(_queued.item) == _item; }))
  {
    return CommonLogic::ResearchCancelRefusal::NeededByQueued;
  }
  return std::nullopt;
}

QueuedResearch Research::Cancel(CommonLogic::ResearchItem _item)
{
  const auto found = std::ranges::find_if(m_queue, [&](const QueuedResearch& _queued) { return _queued.item == _item; });
  if (found == m_queue.end())
  {
    return {};
  }
  const QueuedResearch canceled = *found;
  m_queue.erase(found);
  return canceled;
}

void Research::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_empire.index);
  for (bool& researched : m_researched)
  {
    _archive.Value(researched);
  }
  std::uint64_t count = m_queue.size();
  _archive.Count(count, QUEUED_RESEARCH_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_queue.assign(static_cast<std::size_t>(count), QueuedResearch{});
  }
  for (QueuedResearch& queued : m_queue)
  {
    queued.Serialize(_archive);
  }
}

bool Research::IsConsistent(CommonLogic::SimTime _now) const
{
  for (std::size_t index = 0; index < m_researched.size(); ++index)
  {
    const std::optional<CommonLogic::ResearchItem> earlier = CommonLogic::EarlierItem(static_cast<CommonLogic::ResearchItem>(index));
    if (m_researched[index] && earlier.has_value() && !IsResearched(*earlier))
    {
      return false;
    }
  }
  if (static_cast<std::int32_t>(m_queue.size()) > CommonLogic::RESEARCH_QUEUE_SLOTS)
  {
    return false;
  }
  for (std::size_t index = 0; index < m_queue.size(); ++index)
  {
    const QueuedResearch& queued = m_queue[index];
    const auto before = m_queue.begin() + static_cast<std::ptrdiff_t>(index);
    const bool repeated =
      std::ranges::any_of(m_queue.begin(), before, [&](const QueuedResearch& _earlier) { return _earlier.item == queued.item; });
    const std::optional<CommonLogic::ResearchItem> earlier = CommonLogic::EarlierItem(queued.item);
    const bool earlierFirst =
      !earlier.has_value() || IsResearched(*earlier) ||
      std::ranges::any_of(m_queue.begin(), before, [&](const QueuedResearch& _first) { return _first.item == *earlier; });
    if (!IsItem(queued.item) || repeated || IsResearched(queued.item) || !earlierFirst)
    {
      return false;
    }
    // The first is under way, and none after it.
    if (queued.done.has_value() != (index == 0) || (queued.done.has_value() && *queued.done < _now))
    {
      return false;
    }
  }
  return true;
}

} // namespace GameLogic
