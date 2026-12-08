#include "pch.h"

#include "ResearchReport.h"

#include "SaveArchive.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace CommonLogic
{

namespace
{

// The least a queued item takes on disk: its item, the presence byte of when it is done, when it
// finishes and its refund.
constexpr std::size_t QUEUED_RESEARCH_REPORT_BYTES = 1 + 1 + 8 + 8 + 8;

} // namespace

void QueuedResearchReport::Serialize(NeuronCore::SaveArchive& _archive)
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
  finishes.Serialize(_archive);
  _archive.Value(refund.materialsTenths);
  _archive.Value(refund.propellantTenths);
  if (static_cast<std::uint8_t>(item) >= RESEARCH_ITEM_COUNT)
  {
    _archive.Fail();
  }
}

std::vector<ResearchItem> ResearchReport::QueuedItems() const
{
  std::vector<ResearchItem> items;
  items.reserve(queue.size());
  for (const QueuedResearchReport& queued : queue)
  {
    items.push_back(queued.item);
  }
  return items;
}

void ResearchReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(empire.index);
  _archive.Value(outpost);
  asOf.Serialize(_archive);
  for (bool& item : researched)
  {
    _archive.Value(item);
  }
  std::uint64_t count = queue.size();
  _archive.Count(count, QUEUED_RESEARCH_REPORT_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    // The Lab queues RESEARCH_QUEUE_SLOTS items at most (ADR-031).
    if (count > static_cast<std::uint64_t>(RESEARCH_QUEUE_SLOTS))
    {
      _archive.Fail();
      return;
    }
    queue.assign(static_cast<std::size_t>(count), QueuedResearchReport{});
  }
  for (QueuedResearchReport& queued : queue)
  {
    queued.Serialize(_archive);
  }
}

} // namespace CommonLogic
