#pragma once

#include "PlaceView.h"
#include "SimTime.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace CommonLogic
{

/// The two strips of the timeline (MvpPlan 3.10, S5.3): the next 24 hours and the next 14 days.
inline constexpr SimDuration NEXT_DAY_STRIP = SimDuration::Hours(24);
inline constexpr SimDuration NEXT_FORTNIGHT_STRIP = SimDuration::Days(14);

/// What a timeline item is (MvpPlan 3.10).
enum class TimelineKind : std::uint8_t
{
  Arrival,
  Completion,
  ActBy,
  OrderInFlight,
  ReportDue
};

/// One thing on the timeline: a moment, or a span when it has a start. Every item is worked out from
/// the seat's view, never from the truth (ADR-001).
struct TimelineItem
{
  TimelineKind kind = TimelineKind::ReportDue;
  std::optional<SimTime> from; // a span's start; none for a moment
  SimTime at;                  // the moment, or the span's end
  bool overdue = false;        // a report past its time and not heard
  bool estimated = false;      // worked out from a plan the seat last heard of, not heard itself
  std::uint64_t subject = 0;   // what it is about, by the id its kind uses: an operation for a report due
};

/// Where an item falls on a strip, as fractions of the strip's length: 0 is now, 1 is the end.
struct StripPlacement
{
  std::size_t item = 0;     // its index in the items placed
  double fromFraction = 0;  // the span's start, or the moment itself
  double atFraction = 0;    // the moment, or the span's end
  bool clippedFrom = false; // the span began before now
  bool clippedAt = false;   // the span ends after the strip does
};

/// The items of _items that fall on a strip from _now for _length, in the order given. A moment is
/// on it when it is at or after _now and at or before the end; a span when any of it is, cut to the
/// strip. Nothing else is placed, whatever it is marked.
[[nodiscard]] std::vector<StripPlacement> PlaceOnStrip(std::span<const TimelineItem> _items, SimTime _now, SimDuration _length);

/// The reports due of the seat's operations in motion (the desk's first group, ADR-013): one moment
/// for each, at when its next report is due, overdue once that has passed, its subject the
/// operation.
[[nodiscard]] std::vector<TimelineItem> ReportsDue(const PlaceView& _view, SimTime _now);

} // namespace CommonLogic
