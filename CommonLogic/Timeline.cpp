#include "pch.h"

#include "Timeline.h"

#include "Briefing.h"
#include "Desk.h"
#include "Flight.h"
#include "Ledger.h"
#include "Order.h"
#include "Situation.h"
#include "Track.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace CommonLogic
{

double FractionOnStrip(SimTime _time, SimTime _now, SimDuration _length) noexcept
{
  return static_cast<double>((_time - _now).InMilliseconds()) / static_cast<double>(_length.InMilliseconds());
}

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
    StripPlacement placement;
    placement.item = index;
    if (item.overdue && item.at < _now)
    {
      placement.pinned = true;
      placed.push_back(placement);
      continue;
    }
    const SimTime from = item.from.value_or(item.at);
    if (item.at < _now || from > end || from > item.at)
    {
      continue;
    }
    placement.clippedFrom = from < _now;
    placement.clippedAt = item.at > end;
    placement.fromFraction = FractionOnStrip(std::max(from, _now), _now, _length);
    placement.atFraction = FractionOnStrip(std::min(item.at, end), _now, _length);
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
    item.subject = motion.operation;
    // The desk's rule, so that the strip and the desk agree (ADR-013).
    item.overdue = *motion.due < _now;
    if (item.overdue)
    {
      // "No word since HH:MM", as OverdueAt gives it (the owner's answer 6).
      const OrderRecord* record = _view.FindOrder(motion.operation);
      const std::optional<Overdue> overdue = record != nullptr ? record->OverdueAt(_now) : std::nullopt;
      item.noWordSince = overdue.has_value() ? overdue->noWordSince : record != nullptr ? record->LastWord() : *motion.due;
    }
    items.push_back(item);
  }
  return items;
}

std::vector<TimelineItem> OrdersInFlight(const PlaceView& _view)
{
  std::vector<TimelineItem> items;
  for (const OrderRecord& record : _view.Orders())
  {
    if (record.resultKnown.has_value())
    {
      continue;
    }
    const bool estimated = record.drafted.estimated;
    TimelineItem item;
    item.kind = TimelineKind::OrderInFlight;
    item.from = record.order.sent;
    item.at = record.drafted.resultKnown;
    item.estimated = estimated;
    item.subject = record.order.id;
    item.marks.push_back({record.drafted.lands, estimated});
    item.marks.push_back(record.acknowledged.has_value() ? TimelineMark{*record.acknowledged, false}
                                                         : TimelineMark{record.drafted.acknowledged, estimated});
    item.marks.push_back({record.drafted.done, estimated});
    items.push_back(item);
  }
  return items;
}

std::vector<TimelineItem> Arrivals(const PlaceView& _view, const StarSystem& _system)
{
  std::vector<TimelineItem> items;
  for (const ForceReading& reading : _view.OwnForces())
  {
    const ForceReport& report = reading.report;
    if (!report.flight.has_value())
    {
      continue;
    }
    const std::optional<Flight> flight =
      PlanFlight(_system, report.body, report.flight->to, report.flight->departure, report.flight->profile);
    if (!flight.has_value())
    {
      continue;
    }
    TimelineItem item;
    item.kind = TimelineKind::Arrival;
    item.at = flight->arrival;
    item.estimated = true;
    item.subject = report.force.index;
    item.place = report.flight->to;
    items.push_back(item);
  }

  for (const SituationReading& reading : _view.Situations())
  {
    const Situation& situation = reading.report.situation;
    if (situation.ended.has_value() || !IsAboutSettlement(situation.about.kind) || !situation.contact.has_value())
    {
      continue;
    }
    const Track* track = _view.Find(*situation.contact);
    if (track == nullptr)
    {
      continue;
    }
    const BodyId settlement{static_cast<std::uint16_t>(situation.about.subject)};
    TimelineItem item;
    item.kind = TimelineKind::Arrival;
    item.at = EarliestArrival(track->Current().report, _system, settlement);
    item.estimated = true;
    item.contact = true;
    item.subject = situation.contact->index;
    item.place = settlement;
    item.region = reading.report.region;
    items.push_back(item);
  }
  return items;
}

std::vector<TimelineItem> Completions(const PlaceView& _view)
{
  std::vector<TimelineItem> items;
  for (const OrderRecord& record : _view.Orders())
  {
    const bool build = record.order.kind == OrderKind::BuildStrength || record.order.kind == OrderKind::BuildSensor;
    if (!build || record.lapsed || record.resultKnown.has_value())
    {
      continue;
    }
    TimelineItem item;
    item.kind = TimelineKind::Completion;
    item.at = record.drafted.done;
    item.estimated = record.drafted.estimated;
    item.subject = record.order.id;
    item.place = record.order.site;
    items.push_back(item);
  }

  for (const InMotion& motion : OperationsInMotion(_view))
  {
    const OrderRecord* record = _view.FindOrder(motion.operation);
    if (record == nullptr || record->expected.empty())
    {
      continue;
    }
    TimelineItem item;
    item.kind = TimelineKind::Completion;
    item.at = record->expected.back().at;
    item.estimated = true;
    item.subject = motion.operation;
    item.place = record->order.operation.target;
    items.push_back(item);
  }
  return items;
}

std::vector<TimelineItem> ActBys(const Briefing& _briefing, const PlaceView& _view, const StarSystem& _system)
{
  std::vector<TimelineItem> items;
  for (const BriefingCard& card : _briefing.cards)
  {
    if ((card.group != BriefingGroup::NeedsYou && card.group != BriefingGroup::YoursToChange) || card.situations.empty())
    {
      continue;
    }
    for (const std::size_t reading : card.situations)
    {
      const Situation& situation = _view.Situations()[reading].report.situation;
      const std::optional<ActBy> actBy = ActByOf(_view, situation, _system);
      if (!actBy.has_value())
      {
        continue;
      }
      TimelineItem item;
      item.kind = TimelineKind::ActBy;
      item.at = actBy->at;
      item.estimated = actBy->estimated;
      item.subject = situation.id;
      item.region = card.region;
      if (IsAboutSettlement(situation.about.kind))
      {
        item.place = BodyId{static_cast<std::uint16_t>(situation.about.subject)};
      }
      items.push_back(item);
    }
    if (const std::optional<SimTime> decideBy = card.decideBy; decideBy.has_value())
    {
      TimelineItem item;
      item.kind = card.group == BriefingGroup::NeedsYou ? TimelineKind::DecideBy : TimelineKind::ChangeBy;
      item.at = *decideBy;
      item.estimated = card.actByEstimated;
      item.subject = _view.Situations()[card.situations.front()].report.situation.id;
      item.region = card.region;
      items.push_back(item);
    }
  }
  return items;
}

void HearHere(std::span<TimelineItem> _items, const StarSystem& _system, const DeskInputs& _inputs)
{
  for (TimelineItem& item : _items)
  {
    const bool there = item.kind == TimelineKind::ActBy || (item.kind == TimelineKind::Arrival && item.contact);
    if (!there || !item.region.has_value())
    {
      continue;
    }
    const auto region = std::ranges::find(_inputs.regions, *item.region, &DeskRegion::region);
    if (region == _inputs.regions.end())
    {
      continue;
    }
    // Standing orders that act on no settlement act at the governor.
    const SeatLink link{_inputs.seat, region->governor, _inputs.delayScaleHundredths};
    item.heardHere = link.Heard(_system, item.place.value_or(region->governor), item.at);
  }
}

std::vector<TimelineItem> ReadTimeline(const PlaceView& _view, const StarSystem& _system, const Briefing& _briefing, SimTime _now)
{
  std::vector<TimelineItem> items = Arrivals(_view, _system);
  const auto append = [&items](std::vector<TimelineItem> _more) { items.insert(items.end(), _more.begin(), _more.end()); };
  append(Completions(_view));
  append(ActBys(_briefing, _view, _system));
  append(OrdersInFlight(_view));
  append(ReportsDue(_view, _now));
  return items;
}

} // namespace CommonLogic
