#pragma once

#include "Briefing.h"
#include "Desk.h"
#include "Ids.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "StarSystem.h"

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
  Arrival,       // subject: the own force, or the contact
  Completion,    // subject: the order, a build's or an operation's
  ActBy,         // subject: the situation, in its region's count
  OrderInFlight, // subject: the order
  ReportDue,     // subject: the operation's order
  DecideBy,      // a "Needs you" card's decide by; subject: its first situation, in its region's count
  ChangeBy       // a "Yours to change" card's change by; subject: its first situation, in its region's count
};

/// A moment inside an order's bar: where it lands, is acknowledged and is done (the owner's answer 3).
struct TimelineMark
{
  SimTime at;
  bool estimated = false;
};

/// One thing on the timeline: a moment, or a span when it has a start. Every item is worked out from
/// the seat's view, never from the truth (ADR-001).
struct TimelineItem
{
  TimelineKind kind = TimelineKind::ReportDue;
  std::optional<SimTime> from;        // a span's start; none for a moment
  SimTime at;                         // the moment, or the span's end
  bool estimated = false;             // worked out, not heard: drawn hollow (the owner's answer 7)
  bool overdue = false;               // a report past its time and not heard
  std::optional<SimTime> noWordSince; // an overdue report: the last word of its order
  bool contact = false;               // an arrival: of a contact, not of an own force
  std::optional<PlaceId> region;      // act-by, decide by, change by and a contact's arrival: the region of the situation
  std::optional<BodyId>
    place; // where it happens: an arrival's destination, a build's site or an operation's target, a situation's settlement
  std::uint64_t subject = 0;
  std::vector<TimelineMark> marks;  // an order in flight: lands, acknowledged, done
  std::optional<SimTime> heardHere; // a moment "there": when word of it can reach the seat (HearHere)
};

/// Where _time falls on a strip from _now for _length: 0 at now, 1 at the end.
[[nodiscard]] double FractionOnStrip(SimTime _time, SimTime _now, SimDuration _length) noexcept;

/// Where an item falls on a strip, as fractions of the strip's length.
struct StripPlacement
{
  std::size_t item = 0;     // its index in the items placed
  double fromFraction = 0;  // the span's start, or the moment itself
  double atFraction = 0;    // the moment, or the span's end
  bool clippedFrom = false; // the span began before now
  bool clippedAt = false;   // the span ends after the strip does
  bool pinned = false;      // an overdue report, held at now (the owner's answer 6)
};

/// The items of _items that fall on a strip from _now for _length, in the order given. A moment is
/// on it when it is at or after _now and at or before the end; a span when any of it is, cut to the
/// strip. An overdue item whose moment has passed is pinned at now. Nothing else is placed.
[[nodiscard]] std::vector<StripPlacement> PlaceOnStrip(std::span<const TimelineItem> _items, SimTime _now, SimDuration _length);

/// The reports due of the seat's operations in motion (the desk's first group, ADR-013), each at
/// when its next report is due. One past its time is overdue by the desk's rule, and says when the
/// seat last had word of it.
[[nodiscard]] std::vector<TimelineItem> ReportsDue(const PlaceView& _view, SimTime _now);

/// Every order the seat has sent whose result is not yet known: a bar from when it was sent to when
/// its result is due to be known, with its three moments. An acknowledgement heard is a known mark
/// at when it was heard.
[[nodiscard]] std::vector<TimelineItem> OrdersInFlight(const PlaceView& _view);

/// The arrivals the seat can foresee: each own force by the flight plan last heard of it, and each
/// contact at the settlement an open situation names it against, at the earliest it can arrive
/// there. Both are estimated.
[[nodiscard]] std::vector<TimelineItem> Arrivals(const PlaceView& _view, const StarSystem& _system);

/// What the seat expects to finish: each build it ordered, when the order should be done, estimated
/// as the order's moments are; and each operation in motion, at its last expected moment, which for
/// a founding is the outpost built, estimated.
[[nodiscard]] std::vector<TimelineItem> Completions(const PlaceView& _view);

/// The moments of the Briefing's cards that an order still reaches (Interface.md 7, which widens the
/// owner's answer 4 of S5.3 to "Yours to change"): for each "Needs you" and "Yours to change" card,
/// the act-by of every situation it stands for, by ActByOf, then its decide by or its change by.
/// What is handled for the player has none.
[[nodiscard]] std::vector<TimelineItem> ActBys(const Briefing& _briefing, const PlaceView& _view, const StarSystem& _system);

/// When each moment "there" among _items is heard here (Interface.md 7: its tail to its "heard here"
/// tick): standing orders acting, and a contact arriving, in a region of _inputs, from the place it
/// happens across the region's governor to the seat (D51), as the ledger hears it. Every other item
/// is the seat's own, or is heard as it happens, and has none.
void HearHere(std::span<TimelineItem> _items, const StarSystem& _system, const DeskInputs& _inputs);

/// Everything the timeline shows, from the seat's view and its Briefing, in the order of
/// TimelineKind but for decide by and change by, which follow the act-by they belong to.
[[nodiscard]] std::vector<TimelineItem> ReadTimeline(const PlaceView& _view, const StarSystem& _system, const Briefing& _briefing,
                                                     SimTime _now);

} // namespace CommonLogic
