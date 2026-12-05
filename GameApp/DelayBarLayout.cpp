#include "pch.h"

#include "DelayBarLayout.h"

#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>

namespace GameApp
{

namespace
{

using CommonLogic::DelayMarkKind;
using NeuronClient::Point;
using NeuronClient::Rect;

/// The steps tick times may run at, in minutes; the first that leaves room for the labels is used.
constexpr std::array<std::int64_t, 9> TICK_STEP_MINUTES = {15, 30, 60, 120, 180, 360, 720, 1'440, 2'880};

/// The minute of the clock the run starts at, Monday 07:00 (MvpPlan 3.2).
constexpr std::int64_t RUN_START_CLOCK_MINUTE = RUN_START_HOUR * 60;

/// Between lanes, on a keyed bar: room for the slants to be seen.
constexpr float KEYED_LANE_LINES = 1.6f;

[[nodiscard]] bool Overlap(const Rect& _a, const Rect& _b) noexcept
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

/// Whether the segment from _from to _to passes through _rect (Liang and Barsky's clip).
[[nodiscard]] bool Crosses(Point _from, Point _to, const Rect& _rect) noexcept
{
  const float dx = _to.x - _from.x;
  const float dy = _to.y - _from.y;
  float enter = 0.0f;
  float leave = 1.0f;
  const std::array<float, 4> p = {-dx, dx, -dy, dy};
  const std::array<float, 4> q = {_from.x - _rect.left, _rect.right - _from.x, _from.y - _rect.top, _rect.bottom - _from.y};
  for (std::size_t edge = 0; edge < p.size(); ++edge)
  {
    if (p[edge] == 0.0f)
    {
      if (q[edge] <= 0.0f)
      {
        return false;
      }
      continue;
    }
    const float t = q[edge] / p[edge];
    if (p[edge] < 0.0f)
    {
      enter = std::max(enter, t);
    }
    else
    {
      leave = std::min(leave, t);
    }
    if (enter >= leave)
    {
      return false;
    }
  }
  return true;
}

/// The rows a label of _kind tries, in order.
[[nodiscard]] std::span<const DelayRow> RowsFor(DelayMarkKind _kind) noexcept
{
  static constexpr std::array<DelayRow, 2> NOW = {DelayRow::Ticks, DelayRow::AboveThere};
  static constexpr std::array<DelayRow, 4> THERE = {DelayRow::AboveThere, DelayRow::BelowThere, DelayRow::Caption, DelayRow::AboveHere};
  static constexpr std::array<DelayRow, 4> ARRIVES = {DelayRow::BelowThere, DelayRow::Caption, DelayRow::AboveThere, DelayRow::AboveHere};
  static constexpr std::array<DelayRow, 4> HERE = {DelayRow::AboveHere, DelayRow::Caption, DelayRow::BelowThere, DelayRow::AboveThere};
  switch (_kind)
  {
  case DelayMarkKind::Now:
    return NOW;
  case DelayMarkKind::OrderArrives:
  case DelayMarkKind::CanFall:
    return ARRIVES;
  case DelayMarkKind::ResultHeard:
  case DelayMarkKind::DecideBy:
  case DelayMarkKind::ChangeBy:
    return HERE;
  case DelayMarkKind::StandingOrdersAct:
  case DelayMarkKind::CouldArrive:
    return THERE;
  }
  return THERE;
}

/// The order labels are placed in (Interface.md 5.5): now, the order's two, standing orders act,
/// could arrive, change by or decide by, then the arrow of anything off scale.
[[nodiscard]] int PriorityOf(const CommonLogic::DelayMark& _mark) noexcept
{
  if (_mark.offScale && _mark.kind != DelayMarkKind::Now)
  {
    return 10;
  }
  switch (_mark.kind)
  {
  case DelayMarkKind::Now:
    return 0;
  case DelayMarkKind::OrderArrives:
    return 1;
  case DelayMarkKind::ResultHeard:
    return 2;
  case DelayMarkKind::StandingOrdersAct:
    return 3;
  case DelayMarkKind::CouldArrive:
    return 4;
  case DelayMarkKind::DecideBy:
  case DelayMarkKind::ChangeBy:
    return 5;
  case DelayMarkKind::CanFall:
    return 6;
  }
  return 9;
}

/// The moment a mark is drawn at, in its lane.
[[nodiscard]] CommonLogic::SimTime DrawnAt(const CommonLogic::DelayMark& _mark) noexcept
{
  return _mark.lane == CommonLogic::DelayLane::There ? _mark.there.value_or(_mark.here) : _mark.here;
}

/// The key's words for a mark of a keyed bar.
[[nodiscard]] std::wstring KeyText(const CommonLogic::DelayMark& _mark, CommonLogic::SimTime _now)
{
  const std::wstring there = ClockText(_mark.there.value_or(_mark.here), _now);
  switch (_mark.kind)
  {
  case DelayMarkKind::StandingOrdersAct:
    return L"standing orders " + there;
  case DelayMarkKind::CanFall:
    return L"falls " + there;
  default:
    return DelayLabelText(_mark, _now);
  }
}

} // namespace

std::wstring DelayLabelText(const CommonLogic::DelayMark& _mark, CommonLogic::SimTime _now)
{
  const std::wstring there = ClockText(_mark.there.value_or(_mark.here), _now);
  const std::wstring here = ClockText(_mark.here, _now);
  const std::wstring from = _mark.earliest ? L"from " : L"";
  std::wstring text;
  switch (_mark.kind)
  {
  case DelayMarkKind::Now:
    return L"Now " + here;
  case DelayMarkKind::OrderArrives:
    text = L"arrives " + there;
    break;
  case DelayMarkKind::ResultHeard:
    text = L"result " + here;
    break;
  case DelayMarkKind::StandingOrdersAct:
    text = L"standing orders act at " + from + there;
    break;
  case DelayMarkKind::CouldArrive:
    text = L"could arrive from " + there;
    break;
  case DelayMarkKind::DecideBy:
    text = L"decide by " + here;
    break;
  case DelayMarkKind::ChangeBy:
    text = L"change by " + here;
    break;
  case DelayMarkKind::CanFall:
    text = L"can fall from " + there;
    break;
  }
  return _mark.offScale ? text + L" ›" : text;
}

namespace
{

/// LayOutDelayBar's work. _nearest slides a label to the nearest free place in any of its rows;
/// without it, to the first row that has one.
[[nodiscard]] DelayBarLayout LayOut(const CommonLogic::DelayBar& _bar, const DelayBarDesc& _desc, const LineWidth& _width, bool _nearest)
{
  DelayBarLayout layout;
  const float line = _desc.lineHeightPixels;
  const float mark = _desc.markPixels;
  const float gap = _desc.gapPixels;
  const float top = _desc.area.top;

  // The rows, from the top: two above the there-lane on a full bar, none on a keyed one.
  std::array<Rect, 5> rows{};
  const auto row = [&](float _top) { return Rect{_desc.area.left, _top, _desc.area.right, _top + line}; };
  if (_desc.keyed)
  {
    layout.thereY = top + mark;
    layout.hereY = layout.thereY + line * KEYED_LANE_LINES + mark;
    rows[static_cast<std::size_t>(DelayRow::Ticks)] = row(layout.hereY + mark * 0.5f);
    layout.area = {_desc.area.left, top, _desc.area.right, rows[static_cast<std::size_t>(DelayRow::Ticks)].bottom};
  }
  else
  {
    rows[static_cast<std::size_t>(DelayRow::AboveThere)] = row(top);
    layout.thereY = top + line + mark * 0.5f;
    rows[static_cast<std::size_t>(DelayRow::BelowThere)] = row(layout.thereY + mark * 0.5f);
    rows[static_cast<std::size_t>(DelayRow::Caption)] = row(layout.thereY + mark * 0.5f + line);
    rows[static_cast<std::size_t>(DelayRow::AboveHere)] = row(layout.thereY + mark * 0.5f + line * 2.0f);
    layout.hereY = layout.thereY + mark + line * 3.0f;
    rows[static_cast<std::size_t>(DelayRow::Ticks)] = row(layout.hereY + mark * 0.5f);
    layout.area = {_desc.area.left, top, _desc.area.right, rows[static_cast<std::size_t>(DelayRow::Ticks)].bottom};
  }

  // Room at the left for the marks at now, and at the right for an arrow off scale.
  layout.plotLeft = _desc.area.left + mark;
  layout.plotRight = std::max(layout.plotLeft + 1.0f, _desc.area.right - mark * 2.0f);
  const float arrowX = _desc.area.right - mark * 0.75f;
  const auto xOf = [&](CommonLogic::SimTime _time)
  {
    const double fraction = std::clamp(_bar.FractionOf(_time), 0.0, 1.0);
    return layout.plotLeft + static_cast<float>(fraction) * (layout.plotRight - layout.plotLeft);
  };
  const auto square = [mark](Point _at)
  { return Rect{_at.x - mark * 0.5f, _at.y - mark * 0.5f, _at.x + mark * 0.5f, _at.y + mark * 0.5f}; };

  // The marks and the lines of light, which every label is placed clear of.
  const float nowX = xOf(_bar.now);
  for (const CommonLogic::DelayMark& model : _bar.marks)
  {
    DelayBarMark placed;
    placed.kind = model.kind;
    placed.offScale = model.offScale;
    const float y = model.lane == CommonLogic::DelayLane::Here ? layout.hereY : layout.thereY;
    switch (model.kind)
    {
    case DelayMarkKind::Now:
      layout.lines.push_back({model.kind, {nowX, layout.thereY}, {nowX, layout.hereY}, false});
      continue; // a line, not a mark
    case DelayMarkKind::OrderArrives:
    {
      const Point arrives = {model.offScale ? arrowX : xOf(DrawnAt(model)), layout.thereY};
      layout.lines.push_back({model.kind, {nowX, layout.hereY}, arrives, false});
      placed.at = arrives;
      break;
    }
    case DelayMarkKind::ResultHeard:
    {
      placed.at = {model.offScale ? arrowX : xOf(model.here), layout.hereY};
      const auto arrives = std::ranges::find(layout.marks, DelayMarkKind::OrderArrives, &DelayBarMark::kind);
      if (arrives != layout.marks.end())
      {
        layout.lines.push_back({model.kind, arrives->at, placed.at, false});
      }
      break;
    }
    case DelayMarkKind::StandingOrdersAct:
      placed.at = {model.offScale ? arrowX : xOf(DrawnAt(model)), layout.thereY};
      layout.standingFromX = placed.at.x;
      layout.lines.push_back({model.kind, placed.at, {model.offScale ? arrowX : xOf(model.here), layout.hereY}, true});
      break;
    case DelayMarkKind::DecideBy:
    case DelayMarkKind::ChangeBy:
      placed.at = {model.offScale ? arrowX : xOf(model.here), layout.hereY};
      layout.byToX = placed.at.x;
      break;
    case DelayMarkKind::CouldArrive:
    case DelayMarkKind::CanFall:
      placed.at = {model.offScale ? arrowX : xOf(DrawnAt(model)), y};
      break;
    }
    placed.visual = square(placed.at);
    layout.marks.push_back(placed);
  }

  // The labels, in their order, each in the first free place.
  const auto free = [&](const Rect& _candidate)
  {
    if (_candidate.left < _desc.area.left || _candidate.right > _desc.area.right)
    {
      return false;
    }
    // A label keeps a little room from another at its sides; the rows are already a line apart.
    const Rect padded = {_candidate.left - gap * 0.25f, _candidate.top, _candidate.right + gap * 0.25f, _candidate.bottom};
    return std::ranges::none_of(layout.labels, [&](const DelayBarLabel& _label) { return Overlap(_label.rect, padded); }) &&
           std::ranges::none_of(layout.marks, [&](const DelayBarMark& _mark) { return Overlap(_mark.visual, _candidate); }) &&
           std::ranges::none_of(layout.lines, [&](const DelayBarLine& _line) { return Crosses(_line.from, _line.to, _candidate); });
  };

  std::vector<const CommonLogic::DelayMark*> ordered;
  ordered.reserve(_bar.marks.size());
  for (const CommonLogic::DelayMark& model : _bar.marks)
  {
    ordered.push_back(&model);
  }
  std::ranges::stable_sort(ordered, {}, [](const CommonLogic::DelayMark* _mark) { return PriorityOf(*_mark); });

  for (const CommonLogic::DelayMark* model : ordered)
  {
    if (_desc.keyed && model->kind != DelayMarkKind::Now)
    {
      if (model->kind == DelayMarkKind::ResultHeard)
      {
        continue; // it shares the order's line of the key
      }
      DelayBarKeyLine key{model->kind, KeyText(*model, _bar.now)};
      if (model->kind == DelayMarkKind::OrderArrives)
      {
        const auto result = std::ranges::find(_bar.marks, DelayMarkKind::ResultHeard, &CommonLogic::DelayMark::kind);
        if (result != _bar.marks.end())
        {
          key.text += L" · " + DelayLabelText(*result, _bar.now);
        }
      }
      layout.key.push_back(std::move(key));
      continue;
    }

    const std::wstring text = DelayLabelText(*model, _bar.now);
    const float width = _width(text) + 1.0f;
    float x = nowX;
    if (model->kind != DelayMarkKind::Now)
    {
      const auto found = std::ranges::find(layout.marks, model->kind, &DelayBarMark::kind);
      x = found != layout.marks.end() ? found->at.x : nowX;
    }
    // First beside its mark, to the right and then to the left, in each of its rows in turn; then,
    // where no row has room there, as near its mark as each row allows, the nearest first.
    bool placed = false;
    const float reach = _desc.area.Width();
    const auto tryAt = [&](DelayRow _row, float _slide)
    {
      if (placed || (_desc.keyed && _row != DelayRow::Ticks))
      {
        return;
      }
      const Rect& band = rows[static_cast<std::size_t>(_row)];
      for (const float left : {x + gap + _slide, x - gap - width - _slide})
      {
        const Rect candidate = {left, band.top, left + width, band.bottom};
        if (free(candidate))
        {
          layout.labels.push_back({model->kind, text, candidate, _row});
          placed = true;
          return;
        }
      }
    };
    for (const DelayRow rowName : RowsFor(model->kind))
    {
      tryAt(rowName, 0.0f);
    }
    // Slid along, nearest first: across all its rows at each distance, so that a label is not slid
    // far along an early row where a later one has room near its mark; or, failing a whole layout
    // that way, along each row in turn.
    const int steps = static_cast<int>(reach / std::max(gap, 1.0f));
    if (_nearest)
    {
      for (int step = 0; step < steps && !placed; ++step)
      {
        for (const DelayRow rowName : RowsFor(model->kind))
        {
          tryAt(rowName, gap * static_cast<float>(step + 1));
        }
      }
    }
    else
    {
      for (const DelayRow rowName : RowsFor(model->kind))
      {
        for (int step = 0; step < steps && !placed; ++step)
        {
          tryAt(rowName, gap * static_cast<float>(step + 1));
        }
      }
    }
    if (!placed)
    {
      layout.unplaced.push_back(model->kind);
    }
  }

  // A full bar too narrow for its labels takes the phone's form, with its labels in a key, rather
  // than drop one (Interface.md 5.5: a label with no room is a defect, never a choice).
  if (!_desc.keyed && !layout.unplaced.empty())
  {
    if (_nearest)
    {
      return LayOut(_bar, _desc, _width, false);
    }
    DelayBarDesc keyed = _desc;
    keyed.keyed = true;
    return LayOut(_bar, keyed, _width, false);
  }
  layout.keyed = _desc.keyed;

  // The tick times last, on the clock's round hours; one with no room is dropped.
  const CommonLogic::SimDuration span = _bar.horizon - _bar.now;
  const std::int64_t spanMinutes = std::max<std::int64_t>(1, span.InMilliseconds() / CommonLogic::MILLISECONDS_PER_MINUTE);
  const float tickWidth = _width(ClockText(_bar.now, _bar.now)) + gap * 2.0f;
  const float plotWidth = layout.plotRight - layout.plotLeft;
  std::int64_t step = TICK_STEP_MINUTES.back();
  for (const std::int64_t candidate : TICK_STEP_MINUTES)
  {
    const std::int64_t ticks = spanMinutes / candidate; // whole ticks only
    if (static_cast<float>(ticks) * tickWidth <= plotWidth)
    {
      step = candidate;
      break;
    }
  }
  const std::int64_t nowMinute = _bar.now.InMilliseconds() / CommonLogic::MILLISECONDS_PER_MINUTE;
  const std::int64_t firstClock = ((nowMinute + RUN_START_CLOCK_MINUTE) / step + 1) * step;
  const Rect& tickRow = rows[static_cast<std::size_t>(DelayRow::Ticks)];
  for (std::int64_t clock = firstClock; clock - RUN_START_CLOCK_MINUTE <= nowMinute + spanMinutes; clock += step)
  {
    const CommonLogic::SimTime at =
      CommonLogic::SimTime::Milliseconds((clock - RUN_START_CLOCK_MINUTE) * CommonLogic::MILLISECONDS_PER_MINUTE);
    DelayBarTick tick;
    tick.x = xOf(at);
    tick.text = ClockText(at, _bar.now);
    const float width = _width(tick.text) + 1.0f;
    const Rect candidate = {tick.x - width * 0.5f, tickRow.top, tick.x + width * 0.5f, tickRow.bottom};
    // A tick time keeps a whole gap from every label, "Now" above all, as from another tick (5.5).
    const bool clear =
      free(candidate) &&
      std::ranges::none_of(layout.labels, [&](const DelayBarLabel& _label) { return Overlap(_label.rect, candidate.Inflated(gap)); }) &&
      std::ranges::none_of(layout.ticks, [&](const DelayBarTick& _other)
                           { return _other.rect.has_value() && Overlap(*_other.rect, candidate.Inflated(gap)); });
    if (clear)
    {
      tick.rect = candidate;
    }
    layout.ticks.push_back(std::move(tick));
  }
  return layout;
}

} // namespace

DelayBarLayout LayOutDelayBar(const CommonLogic::DelayBar& _bar, const DelayBarDesc& _desc, const LineWidth& _width)
{
  return LayOut(_bar, _desc, _width, true);
}

} // namespace GameApp
