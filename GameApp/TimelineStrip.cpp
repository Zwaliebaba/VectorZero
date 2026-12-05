#include "pch.h"

#include "TimelineStrip.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::StripPlacement;
using CommonLogic::TimelineItem;
using CommonLogic::TimelineKind;

/// The clock is plain ASCII.
[[nodiscard]] std::wstring Widen(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

/// "Tue 07:00".
[[nodiscard]] std::wstring Clock(SimTime _time, SimDuration _startSinceMonday)
{
  return Widen(CommonLogic::FormatClock(_time, _startSinceMonday));
}

/// "07:00", without the weekday.
[[nodiscard]] std::wstring HoursAndMinutes(SimTime _time, SimDuration _startSinceMonday)
{
  const std::string clock = CommonLogic::FormatClock(_time, _startSinceMonday);
  return Widen(std::string_view(clock).substr(clock.find(' ') + 1));
}

[[nodiscard]] std::wstring_view Estimated(const TimelineItem& _item) noexcept
{
  return _item.estimated ? L" (estimated)" : L"";
}

/// The colour of a kind's mark (Interface.md 7): amber for what asks for the player and for a
/// contact, the accent for an arrival of the player's own, teal for standing orders, violet for an
/// order under way, and the text colour for a report or a completion.
[[nodiscard]] NeuronClient::Color KindColor(const NeuronClient::Theme& _theme, const TimelineItem& _item) noexcept
{
  switch (_item.kind)
  {
  case TimelineKind::Arrival:
    return _item.contact ? _theme.needs : _theme.accent;
  case TimelineKind::ActBy:
    return _theme.standing;
  case TimelineKind::OrderInFlight:
    return _theme.motion;
  case TimelineKind::DecideBy:
  case TimelineKind::ChangeBy:
    return _theme.needs;
  case TimelineKind::ReportDue:
    return _item.overdue ? _theme.warning : _theme.text;
  case TimelineKind::Completion:
    break;
  }
  return _theme.text;
}

// Sizes, as fractions of a touch target.
constexpr float MARK_RADIUS_TARGETS = 0.2f;
constexpr float BAR_MARK_RADIUS_TARGETS = 0.12f;
constexpr float OUTLINE_PIXELS = 2.0f;
constexpr float GLYPH_RADII = 1.2f; // the shape inside a mark, as a width in the mark's radii

// The widget ids of a strip: its chooser, then its marks and its bars, each by its index.
constexpr std::uint64_t CHOOSER_ID = 1;
constexpr std::uint64_t MARK_IDS = 1'000;
constexpr std::uint64_t BAR_IDS = 1'000'000;

} // namespace

std::vector<StripTick> StripTicks(SimTime _now, SimDuration _length, SimDuration _startSinceMonday)
{
  std::vector<StripTick> ticks;
  if (_length <= SimDuration())
  {
    return ticks;
  }
  const bool day = _length <= CommonLogic::NEXT_DAY_STRIP;
  const SimDuration step = day ? SimDuration::Hours(1) : SimDuration::Hours(6);
  const SimDuration majorStep = day ? SimDuration::Hours(6) : SimDuration::Days(1);

  // The first division at or after now, on the run's clock.
  const std::int64_t offset = _startSinceMonday.InMilliseconds();
  const std::int64_t stepMilliseconds = step.InMilliseconds();
  const std::int64_t first =
    (CommonLogic::FloorDivide(_now.InMilliseconds() + offset - 1, stepMilliseconds) + 1) * stepMilliseconds - offset;
  for (SimTime time = SimTime::Milliseconds(first); time <= _now + _length; time += step)
  {
    StripTick tick;
    tick.fraction = CommonLogic::FractionOnStrip(time, _now, _length);
    tick.major = (time.InMilliseconds() + offset) % majorStep.InMilliseconds() == 0;
    if (tick.major)
    {
      tick.label = day ? HoursAndMinutes(time, _startSinceMonday) : Clock(time, _startSinceMonday).substr(0, 3);
    }
    ticks.push_back(std::move(tick));
  }
  return ticks;
}

std::vector<StripCluster> ClusterMoments(std::span<const StripPlacement> _placed, std::span<const TimelineItem> _items, float _widthPixels,
                                         float _targetPixels)
{
  struct Moment
  {
    std::size_t placement;
    float xPixels;
  };
  std::vector<Moment> moments;
  for (std::size_t index = 0; index < _placed.size(); ++index)
  {
    const StripPlacement& placement = _placed[index];
    if (placement.item < _items.size() && (placement.pinned || !_items[placement.item].from.has_value()))
    {
      moments.push_back({index, static_cast<float>(placement.atFraction) * _widthPixels});
    }
  }
  std::ranges::stable_sort(moments, {}, &Moment::xPixels);

  std::vector<StripCluster> clusters;
  float first = 0.0f;
  float last = 0.0f;
  for (const Moment& moment : moments)
  {
    if (clusters.empty() || moment.xPixels - last >= _targetPixels)
    {
      if (!clusters.empty())
      {
        clusters.back().xPixels = (first + last) * 0.5f;
      }
      clusters.emplace_back();
      first = moment.xPixels;
    }
    clusters.back().placements.push_back(moment.placement);
    last = moment.xPixels;
  }
  if (!clusters.empty())
  {
    clusters.back().xPixels = (first + last) * 0.5f;
  }
  return clusters;
}

NeuronClient::Glyph KindGlyph(const TimelineItem& _item) noexcept
{
  switch (_item.kind)
  {
  case TimelineKind::Arrival:
    return NeuronClient::Glyph::Arrow;
  case TimelineKind::Completion:
    return NeuronClient::Glyph::Square;
  case TimelineKind::ActBy:
    return NeuronClient::Glyph::Shield;
  case TimelineKind::OrderInFlight:
    return NeuronClient::Glyph::Arrow;
  case TimelineKind::ReportDue:
    return _item.overdue ? NeuronClient::Glyph::Triangle : NeuronClient::Glyph::Disc;
  case TimelineKind::DecideBy:
  case TimelineKind::ChangeBy:
    return NeuronClient::Glyph::Diamond;
  }
  return NeuronClient::Glyph::Disc;
}

float TimelineStrip::HeightFor(const NeuronClient::Ui& _ui, std::span<const TimelineItem> _items, SimTime _now, SimDuration _length)
{
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(_items, _now, _length);
  const auto bars = std::ranges::count_if(placed, [&](const StripPlacement& _placement)
                                          { return !_placement.pinned && _items[_placement.item].from.has_value(); });
  const float axisHeight = _ui.Measure(L"00:00", _ui.Body(), target * 4.0f).height + spacing;
  // The lane of moments, then each bar's row, as Show lays them out, with a pixel to spare.
  return target + spacing * 0.5f + static_cast<float>(bars) * (target + spacing * 0.5f) + axisHeight + 1.0f;
}

std::wstring NoWordSinceText(SimTime _noWordSince, SimDuration _startSinceMonday)
{
  return L"no word since " + HoursAndMinutes(_noWordSince, _startSinceMonday);
}

std::wstring ItemText(const TimelineItem& _item, SimDuration _startSinceMonday)
{
  std::wstring at = Clock(_item.at, _startSinceMonday);
  switch (_item.kind)
  {
  case TimelineKind::Arrival:
    return _item.contact ? std::format(L"Contact {} can arrive {}{}", _item.subject, at, Estimated(_item))
                         : std::format(L"Force {} arrives {}{}", _item.subject, at, Estimated(_item));
  case TimelineKind::Completion:
    return std::format(L"Order {} completes {}{}", _item.subject, at, Estimated(_item));
  case TimelineKind::ActBy:
    return std::format(L"Act by {}{}", at, Estimated(_item));
  case TimelineKind::OrderInFlight:
  {
    std::wstring text = std::format(L"Order {}", _item.subject);
    if (_item.from.has_value())
    {
      text += L", sent " + Clock(*_item.from, _startSinceMonday);
    }
    if (!_item.marks.empty())
    {
      text += L", lands " + Clock(_item.marks.front().at, _startSinceMonday);
    }
    return std::format(L"{}, result known {}{}", text, at, Estimated(_item));
  }
  case TimelineKind::ReportDue:
    if (_item.overdue)
    {
      return std::format(L"Report of order {} overdue: {}", _item.subject,
                         NoWordSinceText(_item.noWordSince.value_or(_item.at), _startSinceMonday));
    }
    return std::format(L"Report of order {} due {}", _item.subject, at);
  case TimelineKind::DecideBy:
    return std::format(L"Decide by {}{}", at, Estimated(_item));
  case TimelineKind::ChangeBy:
    return std::format(L"Change by {}{}", at, Estimated(_item));
  }
  return at;
}

std::optional<std::size_t> TimelineStrip::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::string_view _name,
                                               std::span<const TimelineItem> _items, SimTime _now, SimDuration _length,
                                               SimDuration _startSinceMonday)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();

  // A merged mark that was tapped: its items, to choose from.
  std::erase_if(m_chooser, [&](std::size_t _item) { return _item >= _items.size(); });
  if (!m_chooser.empty())
  {
    std::vector<std::wstring> rows;
    rows.reserve(m_chooser.size());
    for (const std::size_t item : m_chooser)
    {
      rows.push_back(ItemText(_items[item], _startSinceMonday));
    }
    if (const std::optional<std::size_t> row = _ui.PagedList(NeuronClient::MakeId(_name, CHOOSER_ID), _area, rows, m_chooserList);
        row.has_value())
    {
      const std::size_t chosen = m_chooser[*row];
      m_chooser.clear();
      return chosen;
    }
    if (_ui.EscapePressed())
    {
      m_chooser.clear();
    }
    return std::nullopt;
  }

  NeuronClient::TextStyle small = _ui.Body();
  const float axisHeight = _ui.Measure(L"00:00", small, _area.Width()).height + spacing;
  const NeuronClient::Rect strip = {_area.left, _area.top, _area.right, std::max(_area.top + target, _area.bottom - axisHeight)};
  const float width = strip.Width();
  const auto xOf = [&](double _fraction) { return strip.left + static_cast<float>(_fraction) * width; };

  // The divisions along the bottom.
  draw.Line({strip.left, strip.bottom}, {strip.right, strip.bottom}, 1.0f, theme.mutedText);
  small.align = NeuronClient::TextAlign::Center;
  // Labels that would touch are thinned to every second, third… one, evenly, as the delay bar drops
  // a tick time with no room (Interface.md 5.5, 12.6): on a phone, every other day of the fortnight.
  const std::vector<StripTick> ticks = StripTicks(_now, _length, _startSinceMonday);
  float widest = 0.0f;
  std::vector<float> labelled;
  for (const StripTick& tick : ticks)
  {
    if (!tick.label.empty())
    {
      widest = std::max(widest, std::min(_ui.Measure(tick.label, small, 2.0f * target).width, 2.0f * target));
      labelled.push_back(xOf(tick.fraction));
    }
  }
  const float pitch = labelled.size() > 1 ? labelled[1] - labelled[0] : width;
  const auto stride = static_cast<std::size_t>(std::max(1.0f, std::ceil((widest + spacing) / std::max(pitch, 1.0f))));
  std::size_t labelIndex = 0;
  for (const StripTick& tick : ticks)
  {
    const float x = xOf(tick.fraction);
    draw.Line({x, strip.bottom}, {x, strip.bottom - (tick.major ? spacing : spacing * 0.5f)}, 1.0f, theme.mutedText);
    if (!tick.label.empty() && labelIndex++ % stride == 0)
    {
      draw.Text(tick.label, small, {x - target, strip.bottom + spacing * 0.5f, x + target, _area.bottom}, theme.mutedText);
    }
  }

  const std::vector<StripPlacement> placed = CommonLogic::PlaceOnStrip(_items, _now, _length);
  std::optional<std::size_t> chosen;

  // The lane of moments, merged where they crowd.
  const float laneY = strip.top + target * 0.5f;
  const float radius = target * MARK_RADIUS_TARGETS;
  const std::vector<StripCluster> clusters = ClusterMoments(placed, _items, width, target);

  // A moment "there" has a tail down to its "heard here" tick on the axis (Interface.md 7), drawn
  // first so that the marks cover it. Past the strip's end it runs to the edge, with no tick.
  for (const StripCluster& cluster : clusters)
  {
    const TimelineItem& item = _items[placed[cluster.placements.front()].item];
    if (cluster.placements.size() != 1 || !item.heardHere.has_value() || *item.heardHere < item.at)
    {
      continue;
    }
    const double heard = CommonLogic::FractionOnStrip(*item.heardHere, _now, _length);
    const float from = strip.left + std::clamp(cluster.xPixels, radius, width - radius);
    const float to = xOf(std::min(heard, 1.0));
    draw.Line({from, laneY}, {to, strip.bottom}, OUTLINE_PIXELS * 0.5f, theme.mutedText);
    if (heard <= 1.0)
    {
      draw.Line({to, strip.bottom}, {to, strip.bottom - spacing}, OUTLINE_PIXELS, KindColor(theme, item));
    }
  }

  for (std::size_t index = 0; index < clusters.size(); ++index)
  {
    const StripCluster& cluster = clusters[index];
    const StripPlacement& placement = placed[cluster.placements.front()];
    const TimelineItem& item = _items[placement.item];
    const bool single = cluster.placements.size() == 1;
    const bool hollow = single && item.estimated;
    const NeuronClient::Color color = single ? KindColor(theme, item) : theme.accent;
    const NeuronClient::Point center = {strip.left + std::clamp(cluster.xPixels, radius, width - radius), laneY};
    if (_ui.Mark(NeuronClient::MakeId(_name, MARK_IDS + index), center, radius, hollow ? theme.background : color))
    {
      if (single)
      {
        chosen = placement.item;
      }
      else
      {
        for (const std::size_t member : cluster.placements)
        {
          m_chooser.push_back(placed[member].item);
        }
        m_chooserList = {};
      }
    }
    if (hollow)
    {
      draw.StrokeCircle(center, radius, OUTLINE_PIXELS, color);
    }
    if (single)
    {
      // The kind's shape inside the mark, so that colour is never alone (D49).
      const float glyph = radius * GLYPH_RADII;
      _ui.DrawGlyph(KindGlyph(item), {center.x - glyph * 0.5f, center.y - glyph * 0.5f, center.x + glyph * 0.5f, center.y + glyph * 0.5f},
                    hollow ? color : theme.background);
    }
    NeuronClient::TextStyle label = _ui.Body();
    const NeuronClient::Rect beside = {center.x + radius + spacing * 0.5f, strip.top, strip.right, strip.top + target};
    if (!single)
    {
      draw.Text(std::format(L"{}", cluster.placements.size()), label, beside, theme.text);
    }
    else if (placement.pinned)
    {
      // Overdue: a second ring, and what was last heard.
      draw.StrokeCircle(center, radius + OUTLINE_PIXELS * 2.0f, OUTLINE_PIXELS, theme.text);
      draw.Text(L"Overdue: " + NoWordSinceText(item.noWordSince.value_or(item.at), _startSinceMonday), label, beside, theme.text);
    }
  }

  // One bar for each order in flight, from sent to result known; the stretch from sent to lands is
  // the delay, drawn in the accent.
  float rowTop = strip.top + target + spacing * 0.5f;
  for (std::size_t index = 0; index < placed.size(); ++index)
  {
    const StripPlacement& placement = placed[index];
    const TimelineItem& item = _items[placement.item];
    if (placement.pinned || !item.from.has_value())
    {
      continue;
    }
    if (rowTop + target > strip.bottom - spacing * 0.5f)
    {
      break;
    }
    const float left = xOf(placement.fromFraction);
    const float right = std::max(xOf(placement.atFraction), left + OUTLINE_PIXELS);
    if (_ui.Button(NeuronClient::MakeId(_name, BAR_IDS + index), {left, rowTop, right, rowTop + target}, L""))
    {
      chosen = placement.item;
    }
    const float barY = rowTop + target * 0.5f;
    if (!item.marks.empty() && item.marks.front().at > _now)
    {
      const float lands = xOf(std::min(1.0, CommonLogic::FractionOnStrip(item.marks.front().at, _now, _length)));
      draw.Line({left, barY}, {lands, barY}, target * 0.25f, theme.motion);
    }
    const float markRadius = target * BAR_MARK_RADIUS_TARGETS;
    for (const CommonLogic::TimelineMark& mark : item.marks)
    {
      const double fraction = CommonLogic::FractionOnStrip(mark.at, _now, _length);
      if (fraction < 0.0 || fraction > 1.0)
      {
        continue;
      }
      const NeuronClient::Point at = {xOf(fraction), barY};
      if (mark.estimated)
      {
        draw.FillCircle(at, markRadius, theme.background);
        draw.StrokeCircle(at, markRadius, OUTLINE_PIXELS, theme.text);
      }
      else
      {
        draw.FillCircle(at, markRadius, theme.text);
      }
    }
    rowTop += target + spacing * 0.5f;
  }
  return chosen;
}

} // namespace GameApp
