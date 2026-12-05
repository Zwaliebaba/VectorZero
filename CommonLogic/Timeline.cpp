#include "pch.h"

#include "Timeline.h"

#include "Desk.h"

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

namespace CommonLogic
{

namespace
{

/// Where _time falls on a strip from _now for _length, as a fraction of its length.
[[nodiscard]] double FractionOf(SimTime _time, SimTime _now, SimDuration _length) noexcept
{
  return static_cast<double>((_time - _now).InMilliseconds()) / static_cast<double>(_length.InMilliseconds());
}

} // namespace

std::vector<StripPlacement> PlaceOnStrip(std::span<const TimelineItem> _items, SimTime _now, SimDuration _length)
{
  std::vector<StripPlacement> placed;
  if (_length <= SimDuration())
  {
    return placed;
  }
  const SimTime end = _now + _length;
  for (std::size_t index = 0; index < _items.size(); ++index)
  {
    const TimelineItem& item = _items[index];
    const SimTime from = item.from.value_or(item.at);
    if (item.at < _now || from > end || from > item.at)
    {
      continue;
    }
    StripPlacement placement;
    placement.item = index;
    placement.clippedFrom = from < _now;
    placement.clippedAt = item.at > end;
    placement.fromFraction = FractionOf(std::max(from, _now), _now, _length);
    placement.atFraction = FractionOf(std::min(item.at, end), _now, _length);
    placed.push_back(placement);
  }
  return placed;
}

std::vector<TimelineItem> ReportsDue(const PlaceView& _view, SimTime _now)
{
  std::vector<TimelineItem> items;
  for (const InMotion& motion : OperationsInMotion(_view))
  {
    if (!motion.due.has_value())
    {
      continue;
    }
    TimelineItem item;
    item.kind = TimelineKind::ReportDue;
    item.at = *motion.due;
    // The desk's rule, so that the strip and the desk agree (ADR-013).
    item.overdue = *motion.due < _now;
    item.subject = motion.operation;
    items.push_back(item);
  }
  return items;
}

} // namespace CommonLogic
