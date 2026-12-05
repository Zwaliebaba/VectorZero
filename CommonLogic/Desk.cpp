#include "pch.h"

#include "Desk.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace CommonLogic
{

namespace
{

/// Whether the seat has sent an answer to _situation that has not lapsed: an answer to its region
/// with its premise, landing no earlier than it opened, which is when the governor would carry it out.
[[nodiscard]] bool AnswerSent(const PlaceView& _view, PlaceId _region, const Situation& _situation)
{
  return std::ranges::any_of(_view.Orders(),
                             [&](const OrderRecord& _record)
                             {
                               return _record.order.kind == OrderKind::Answer && _record.order.recipient == _region &&
                                      _record.order.premise == _situation.about && !_record.lapsed &&
                                      _record.drafted.lands >= _situation.opened;
                             });
}

/// Where a report of a region goes: on the desk as a decision, or under the region.
struct Placement
{
  std::optional<DecisionLine> decision;
  RegionReportKind kind = RegionReportKind::DoctrineApplied;
};

[[nodiscard]] Placement Place(const PlaceView& _view, const StarSystem& _system, const DeskInputs& _inputs, const SeatLink& _link,
                              std::size_t _reading)
{
  const SituationReport& report = _view.Situations()[_reading].report;
  const Situation& situation = report.situation;
  if (situation.applied.has_value() && situation.byOrder)
  {
    return {std::nullopt, RegionReportKind::AnsweredByOrder};
  }
  if (AnswerSent(_view, report.region, situation))
  {
    return {std::nullopt, RegionReportKind::AnswerSent};
  }
  if (situation.applied.has_value())
  {
    return {std::nullopt, RegionReportKind::DoctrineApplied};
  }
  if (situation.ended.has_value())
  {
    return {std::nullopt, RegionReportKind::EndedUnanswered};
  }

  DecisionLine line;
  line.region = report.region;
  line.situation = situation.id;
  line.reading = _reading;
  line.lands = _link.Lands(_system, _inputs.now);
  line.actBy = situation.actBy;
  if (!line.actBy.has_value() && IsAboutSettlement(situation.about.kind))
  {
    const ArrivalBound arrival = ArrivalBoundOf(_view, situation, _system);
    if (NoSiegeHeard(situation, arrival, _link, _system, _inputs.now))
    {
      return {std::nullopt, RegionReportKind::NoSiegeHeard};
    }
    line.actBy = EstimatedActBy(situation, arrival.at);
    line.actByEstimated = true;
  }
  if (line.actBy.has_value())
  {
    if (*line.actBy - situation.opened < SimDuration::Hours(SHORT_WINDOW_HOURS))
    {
      return {std::nullopt, RegionReportKind::ShortWindow};
    }
    if (line.lands >= *line.actBy)
    {
      return {std::nullopt, RegionReportKind::TooLate};
    }
    line.leaveBy = _link.LeaveBy(_system, *line.actBy);
  }
  return {line, RegionReportKind::DoctrineApplied};
}

} // namespace

Desk ReadDesk(const PlaceView& _view, const StarSystem& _system, const DeskInputs& _inputs)
{
  Desk desk;
  const auto earlier = [&desk](SimTime _moment)
  {
    if (!desk.nothingNeedsYouBefore.has_value() || _moment < *desk.nothingNeedsYouBefore)
    {
      desk.nothingNeedsYouBefore = _moment;
    }
  };

  // 1. In motion, the report due soonest first; an operation that expects none last.
  std::vector<MotionLine> motion;
  for (const InMotion& item : _inputs.inMotion)
  {
    motion.push_back({item, item.due.has_value() && *item.due < _inputs.now});
    if (item.due.has_value())
    {
      earlier(*item.due);
    }
  }
  std::ranges::stable_sort(motion,
                           [](const MotionLine& _a, const MotionLine& _b)
                           {
                             if (_a.item.due.has_value() != _b.item.due.has_value())
                             {
                               return _a.item.due.has_value();
                             }
                             return _a.item.due < _b.item.due || (_a.item.due == _b.item.due && _a.item.operation < _b.item.operation);
                           });

  // 2 and 3. Each situation is a decision, or a report under its region.
  std::vector<DecisionLine> decisions;
  std::vector<RegionLine> regions;
  for (const DeskRegion& region : _inputs.regions)
  {
    const SeatLink link{_inputs.seat, region.governor, _inputs.delayScaleHundredths};
    RegionLine line{region.region, {}};
    for (std::size_t index = 0; index < _view.Situations().size(); ++index)
    {
      if (_view.Situations()[index].report.region != region.region)
      {
        continue;
      }
      Placement placement = Place(_view, _system, _inputs, link, index);
      if (placement.decision.has_value())
      {
        if (placement.decision->leaveBy.has_value())
        {
          earlier(*placement.decision->leaveBy);
        }
        decisions.push_back(*placement.decision);
      }
      else
      {
        line.reports.push_back({placement.kind, index});
      }
    }
    for (std::size_t index = 0; index < _view.LastTransmissions().size(); ++index)
    {
      if (_system.SameGroup(_view.LastTransmissions()[index].transmission.settlement, region.governor))
      {
        line.reports.push_back({RegionReportKind::LastTransmission, index});
      }
    }
    if (!line.reports.empty())
    {
      regions.push_back(std::move(line));
    }
  }
  std::ranges::stable_sort(decisions,
                           [](const DecisionLine& _a, const DecisionLine& _b)
                           {
                             if (_a.leaveBy.has_value() != _b.leaveBy.has_value())
                             {
                               return _a.leaveBy.has_value();
                             }
                             if (_a.leaveBy != _b.leaveBy)
                             {
                               return _a.leaveBy < _b.leaveBy;
                             }
                             return _a.region < _b.region || (_a.region == _b.region && _a.situation < _b.situation);
                           });

  for (const MotionLine& line : motion)
  {
    desk.entries.emplace_back(line);
  }
  for (const DecisionLine& line : decisions)
  {
    desk.entries.emplace_back(line);
  }
  for (RegionLine& line : regions)
  {
    desk.entries.emplace_back(std::move(line));
  }
  for (const Opportunity& opportunity : _inputs.opportunities)
  {
    desk.entries.emplace_back(OpportunityLine{opportunity});
  }
  return desk;
}

std::vector<InMotion> OperationsInMotion(const PlaceView& _view)
{
  const std::span<const OrderRecord> orders = _view.Orders();
  const auto superseded = [&](const OrderRecord& _record)
  {
    return std::ranges::any_of(orders,
                               [&](const OrderRecord& _later)
                               {
                                 return _later.order.kind == OrderKind::Operation && _later.order.id > _record.order.id &&
                                        _later.order.recipient == _record.order.recipient && _later.acknowledged.has_value();
                               });
  };
  std::vector<InMotion> inMotion;
  for (const OrderRecord& record : orders)
  {
    const Expectation* next = record.NextExpected();
    if (record.order.kind != OrderKind::Operation || record.lapsed || next == nullptr || superseded(record))
    {
      continue;
    }
    const auto report = static_cast<std::uint32_t>(next - record.expected.data());
    inMotion.push_back({record.order.id, report, next->due});
  }
  return inMotion;
}

} // namespace CommonLogic
