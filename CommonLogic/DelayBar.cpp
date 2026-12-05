#include "pch.h"

#include "DelayBar.h"

#include <algorithm>
#include <optional>
#include <vector>

namespace CommonLogic
{

namespace
{

/// The ledger's first row of _event, if it has one.
[[nodiscard]] const LedgerRow* RowOf(const Ledger& _ledger, LedgerEvent _event)
{
  const auto found = std::ranges::find(_ledger.rows, _event, &LedgerRow::event);
  return found == _ledger.rows.end() ? nullptr : &*found;
}

/// A mark in the there-lane from a ledger row.
[[nodiscard]] DelayMark ThereMark(DelayMarkKind _kind, const LedgerRow& _row)
{
  DelayMark mark;
  mark.kind = _kind;
  mark.lane = DelayLane::There;
  mark.there = _row.there;
  mark.here = _row.here;
  mark.earliest = _row.earliest;
  mark.known = _row.mark == LedgerMark::Known;
  return mark;
}

} // namespace

double DelayBar::FractionOf(SimTime _time) const noexcept
{
  const std::int64_t span = (horizon - now).InMilliseconds();
  return span <= 0 ? 0.0 : static_cast<double>((_time - now).InMilliseconds()) / static_cast<double>(span);
}

DelayBar DelayBarModel(const Ledger& _ledger, SimTime _now, std::optional<SimTime> _decideBy, bool _changeBy)
{
  DelayBar bar;
  bar.now = _now;

  DelayMark now;
  now.kind = DelayMarkKind::Now;
  now.lane = DelayLane::Both;
  now.here = _now;
  now.known = true;
  bar.marks.push_back(now);

  DelayMark arrives;
  arrives.kind = DelayMarkKind::OrderArrives;
  arrives.lane = DelayLane::There;
  arrives.there = _ledger.order.lands;
  arrives.here = _now;
  bar.marks.push_back(arrives);

  DelayMark result;
  result.kind = DelayMarkKind::ResultHeard;
  result.lane = DelayLane::Here;
  result.here = _ledger.order.resultKnown;
  bar.marks.push_back(result);

  if (const LedgerRow* answered = RowOf(_ledger, LedgerEvent::Answered); answered != nullptr && answered->there.has_value())
  {
    bar.marks.push_back(ThereMark(DelayMarkKind::StandingOrdersAct, *answered));
  }
  if (const LedgerRow* arrived = RowOf(_ledger, LedgerEvent::Arrived); arrived != nullptr && arrived->there.has_value())
  {
    bar.marks.push_back(ThereMark(DelayMarkKind::CouldArrive, *arrived));
  }
  if (_decideBy.has_value())
  {
    DelayMark by;
    by.kind = _changeBy ? DelayMarkKind::ChangeBy : DelayMarkKind::DecideBy;
    by.lane = DelayLane::Here;
    by.here = *_decideBy;
    bar.marks.push_back(by);
  }
  const LedgerRow* falls = RowOf(_ledger, LedgerEvent::Falls);
  if (falls != nullptr && falls->there.has_value())
  {
    bar.marks.push_back(ThereMark(DelayMarkKind::CanFall, *falls));
  }

  // The horizon holds the card's last moment that is not the fall, in either clock.
  SimTime last = _now + DELAY_BAR_SHORTEST;
  for (const DelayMark& mark : bar.marks)
  {
    if (mark.kind == DelayMarkKind::CanFall)
    {
      continue;
    }
    last = std::max({last, mark.here, mark.there.value_or(mark.here)});
  }
  bar.horizon = std::min(last, _now + DELAY_BAR_LONGEST);
  for (DelayMark& mark : bar.marks)
  {
    mark.offScale = std::max(mark.here, mark.there.value_or(mark.here)) > bar.horizon;
  }
  return bar;
}

} // namespace CommonLogic
